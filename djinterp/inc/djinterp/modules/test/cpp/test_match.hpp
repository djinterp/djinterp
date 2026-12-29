/*******************************************************************************
* djinterp [test]                                                 test_match.hpp
*
* Matcher objects, for the C++ face: a check that a value matches a
* description, D_TEST_EXPECT_MATCH(value, matcher), showing the value and
* the description beneath a failure, as test_compare.hpp's checks show theirs.
*   A matcher is any object with `bool matches(const T&) const` for the
* value's type and `std::string describe() const`; those here are made by
* functions:
*   - near_abs(b, tolerance), near_rel(b, tolerance), near_ulps(b, count):
*     a number near b, as c/test_match.h's NEAR checks have it (not near,
*     which Windows' headers define away);
*   - eq, ne, lt, le, gt, ge (x): a value compared with x by its operator;
*     in_range(low, high): from low to high, both included;
*   - contains(x): a string holding x, or a container holding an element
*     equal to x; starts_with(p), ends_with(p), matches_glob(p): a string;
*   - is_empty(), size_is(n): a container or string, by its size;
*     each(m): every element matching m; elements_are(a, b, ...): the
*     elements, in order, equal to those given;
*   - all_of(m, ...), any_of(m, ...), not_(m): matchers together.
*   A string is a `const char*` or anything with `c_str()`; a container
* anything with begin() and end().
*
* HOW TO USE
* ----------
*     D_TEST_EXPECT_MATCH(area(circle), near_abs(3.14159265, 1e-8));
*     D_TEST_EXPECT_MATCH(message, all_of(contains("timeout"),
*                                         not_(ends_with("."))));
*     D_TEST_REQUIRE_MATCH(ranks, each(in_range(1, 10)));
*     D_TEST_EXPECT_MATCH(names, elements_are("alpha", "beta"));
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A value shown is cut
* to the options' value_width (c/test_compare.h).
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/test_match.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE PIECES
    ----------
    1.  Strings and containers
2.  MATCHERS
    --------
    1.  Numbers
    2.  Comparisons and ranges
    3.  Strings
    4.  Containers
    5.  Matchers together
3.  CHECK MACROS
    ------------
    1.  Recording
    2.  D_TEST_CHECK_MATCH
    3.  D_TEST_EXPECT_MATCH
    4.  D_TEST_REQUIRE_MATCH
*/

#ifndef DJINTERP_TEST_MATCH_HPP
#define DJINTERP_TEST_MATCH_HPP 1

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../../../env/env.h"         // D_ENV_LANG_*
#include "../c/test_match.h"          // d_test_is_near, d_test_str_is
#include "./test_compare.hpp"         // shown, DTestOp

// C++11 and later: below it, the C checks are the checks
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>           // std::size_t
#include <initializer_list>  // std::initializer_list
#include <iterator>          // std::begin, std::end, std::distance
#include <string>            // std::string
#include <type_traits>       // std::enable_if, std::is_convertible
#include <utility>           // std::declval
#include <vector>            // std::vector


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  THE PIECES
//==============================================================================

// 1.1    Strings and containers
//------------------------------------------------------------------------------
NS_INTERNAL

    // DTestHasCStr
    //   trait: whether a type has c_str(), as a string does.
    template<typename T,
             typename = void>
    struct DTestHasCStr : std::false_type
    {};

    template<typename T>
    struct DTestHasCStr<T,
                        decltype((void)std::declval<const T&>().c_str())>
        : std::true_type
    {};

    // DTestIsText
    //   trait: whether a value is a string: a C string or one with c_str().
    template<typename T>
    struct DTestIsText
        : std::integral_constant<bool,
                                 ( (std::is_convertible<const T&,
                                                        const char*>::value) ||
                                   (DTestHasCStr<T>::value) )>
    {};

    // DTestIsRange
    //   trait: whether a value has begin() and end(), as a container does.
    template<typename T,
             typename = void>
    struct DTestIsRange : std::false_type
    {};

    template<typename T>
    struct DTestIsRange<T,
                        decltype((void)std::begin(std::declval<const T&>()),
                                 (void)std::end(std::declval<const T&>()))>
        : std::true_type
    {};

    /**
     * @brief A C string as itself.
     *
     * @param[in] _text  the string.
     * @return `_text`.
     */
    inline
    const char*
    test_text(
        const char* _text
    )
    {
        return _text;
    }

    /**
     * @brief A string by its c_str().
     *
     * @param[in] _text  the string.
     * @return its characters.
     */
    template<typename T>
    inline
    typename std::enable_if<DTestHasCStr<T>::value,
                            const char*>::type
    test_text(
        const T& _text
    )
    {
        return _text.c_str();
    }

    /**
     * @brief A string's size.
     *
     * @param[in] _value  the string.
     * @return its characters, 0 for a null one.
     */
    template<typename T>
    inline
    typename std::enable_if<DTestIsText<T>::value,
                            std::size_t>::type
    test_size(
        const T& _value
    )
    {
        const char* const text = test_text(_value);

        return (text != nullptr) ? std::string(text).size() : 0u;
    }

    /**
     * @brief test_size, for a container: its elements, counted.
     *
     * @param[in] _value  the container.
     * @return how many it has.
     */
    template<typename T>
    inline
    typename std::enable_if<( (!DTestIsText<T>::value) &&
                              (DTestIsRange<T>::value) ),
                            std::size_t>::type
    test_size(
        const T& _value
    )
    {
        return static_cast<std::size_t>(std::distance(std::begin(_value),
                                                      std::end(_value)));
    }

    /**
     * @brief Shows a value as test_compare.hpp's checks do: by to_test_text.
     *
     * @param[in] _value  the value.
     * @return it, as text.
     */
    template<typename T>
    inline
    typename std::enable_if<( (DTestIsText<T>::value) ||
                              (!DTestIsRange<T>::value) ),
                            std::string>::type
    test_shown(
        const T& _value
    )
    {
        return shown(_value);
    }

    /**
     * @brief Shows a container: its elements, each by to_test_text, in
     *        braces; the run's value_width cuts a long one.
     *
     * @param[in] _value  the container.
     * @return it, as text.
     */
    template<typename T>
    inline
    typename std::enable_if<( (!DTestIsText<T>::value) &&
                              (DTestIsRange<T>::value) ),
                            std::string>::type
    test_shown(
        const T& _value
    )
    {
        std::string text  = "{";
        bool        first = true;

        // each element, shown
        for (const auto& element : _value)
        {
            text += (first) ? "" : ", ";
            text += test_shown(element);
            first = false;
        }

        return text + "}";
    }

    // DTestHeld
    //   alias: the type a matcher keeps for a value given it: itself, or for
    // an array, such as a string literal, a pointer to its const elements.
    template<typename X>
    using DTestHeld = typename std::decay<const X>::type;

NS_END  // internal


//==============================================================================
// 2.  MATCHERS
//==============================================================================

// 2.1    Numbers
//------------------------------------------------------------------------------
// DTestNear
//   class: a number near another, as d_test_is_near has it (D_TEST_NEAR_*).
class DTestNear
{
public:
    DTestNear(
        double _target,
        double _tolerance,
        int    _how
    )
        : m_target(_target),
          m_tolerance(_tolerance),
          m_how(_how)
    {}

    /**
     * @brief Whether a number is near the target.
     *
     * @param[in] _value  the number.
     * @return `true` when it is near the target.
     */
    template<typename T>
    bool
    matches(
        const T& _value
    ) const
    {
        return d_test_is_near(m_how,
                              static_cast<double>(_value),
                              m_target,
                              m_tolerance);
    }

    /**
     * @brief "is near TARGET within TOLERANCE", its kind said.
     *
     * @return the words, for a failure's message.
     */
    std::string
    describe() const
    {
        return "is near " + internal::shown(m_target) + " within " +
               internal::shown(m_tolerance) +
               ( (m_how == D_TEST_NEAR_ULP) ? " ulps"
               : (m_how == D_TEST_NEAR_REL) ? " relative"
                                            : "" );
    }

private:
    double m_target;     // what it is near
    double m_tolerance;  // how near
    int    m_how;        // D_TEST_NEAR_*
};

/**
 * @brief A number within an absolute tolerance of `_target`.
 *
 * @param[in] _target     what the number is near.
 * @param[in] _tolerance  how far from it, at most.
 * @return the matcher.
 */
inline
DTestNear
near_abs(
    double _target,
    double _tolerance
)
{
    return DTestNear(_target,
                     _tolerance,
                     D_TEST_NEAR_ABS);
}

/**
 * @brief A number within `_tolerance` times the larger magnitude.
 *
 * @param[in] _target     what the number is near.
 * @param[in] _tolerance  how far from it, at most, as a part of the larger
 *                        magnitude.
 * @return the matcher.
 */
inline
DTestNear
near_rel(
    double _target,
    double _tolerance
)
{
    return DTestNear(_target,
                     _tolerance,
                     D_TEST_NEAR_REL);
}

/**
 * @brief A number within `_count` doubles of `_target`.
 *
 * @param[in] _target  what the number is near.
 * @param[in] _count   how many doubles from it, at most.
 * @return the matcher.
 */
inline
DTestNear
near_ulps(
    double _target,
    double _count
)
{
    return DTestNear(_target,
                     _count,
                     D_TEST_NEAR_ULP);
}

// 2.2    Comparisons and ranges
//------------------------------------------------------------------------------
// DTestCompared
//   class: a value compared with another by its operator (D_TEST_OP_*).
template<int      Op,
         typename X>
class DTestCompared
{
public:
    explicit
    DTestCompared(
        const X& _other
    )
        : m_other(_other)
    {}

    /**
     * @brief Whether `_value OP other` holds.
     *
     * @param[in] _value  the value, the operator's left side.
     * @return `true` when the comparison holds.
     */
    template<typename T>
    bool
    matches(
        const T& _value
    ) const
    {
        return internal::DTestOp<Op>::apply(_value,
                                            m_other);
    }

    /**
     * @brief "is OP OTHER".
     *
     * @return the words, for a failure's message.
     */
    std::string
    describe() const
    {
        return std::string("is ") + d_test_op_text(Op) + " " +
               internal::shown(m_other);
    }

private:
    X m_other;  // what it is compared with
};

/**
 * @brief A value == `_other`.
 *
 * @param[in] _other  the other value, copied.
 * @return the matcher.
 */
template<typename X>
inline
DTestCompared<D_TEST_OP_EQ, internal::DTestHeld<X>>
eq(
    const X& _other
)
{
    return DTestCompared<D_TEST_OP_EQ, internal::DTestHeld<X>>(_other);
}

/**
 * @brief A value != `_other`.
 *
 * @param[in] _other  the other value, copied.
 * @return the matcher.
 */
template<typename X>
inline
DTestCompared<D_TEST_OP_NE, internal::DTestHeld<X>>
ne(
    const X& _other
)
{
    return DTestCompared<D_TEST_OP_NE, internal::DTestHeld<X>>(_other);
}

/**
 * @brief A value < `_other`.
 *
 * @param[in] _other  the other value, copied.
 * @return the matcher.
 */
template<typename X>
inline
DTestCompared<D_TEST_OP_LT, internal::DTestHeld<X>>
lt(
    const X& _other
)
{
    return DTestCompared<D_TEST_OP_LT, internal::DTestHeld<X>>(_other);
}

/**
 * @brief A value <= `_other`.
 *
 * @param[in] _other  the other value, copied.
 * @return the matcher.
 */
template<typename X>
inline
DTestCompared<D_TEST_OP_LE, internal::DTestHeld<X>>
le(
    const X& _other
)
{
    return DTestCompared<D_TEST_OP_LE, internal::DTestHeld<X>>(_other);
}

/**
 * @brief A value > `_other`.
 *
 * @param[in] _other  the other value, copied.
 * @return the matcher.
 */
template<typename X>
inline
DTestCompared<D_TEST_OP_GT, internal::DTestHeld<X>>
gt(
    const X& _other
)
{
    return DTestCompared<D_TEST_OP_GT, internal::DTestHeld<X>>(_other);
}

/**
 * @brief A value >= `_other`.
 *
 * @param[in] _other  the other value, copied.
 * @return the matcher.
 */
template<typename X>
inline
DTestCompared<D_TEST_OP_GE, internal::DTestHeld<X>>
ge(
    const X& _other
)
{
    return DTestCompared<D_TEST_OP_GE, internal::DTestHeld<X>>(_other);
}

// DTestInRange
//   class: a value from a low bound to a high one, both included.
template<typename X>
class DTestInRange
{
public:
    DTestInRange(
        const X& _low,
        const X& _high
    )
        : m_low(_low),
          m_high(_high)
    {}

    /**
     * @brief Whether `low <= value <= high`.
     *
     * @param[in] _value  the value.
     * @return `true` when it is in the range.
     */
    template<typename T>
    bool
    matches(
        const T& _value
    ) const
    {
        return ( (internal::DTestOp<D_TEST_OP_GE>::apply(_value,
                                                         m_low)) &&
                 (internal::DTestOp<D_TEST_OP_LE>::apply(_value,
                                                         m_high)) );
    }

    /**
     * @brief "is in [LOW, HIGH]".
     *
     * @return the words, for a failure's message.
     */
    std::string
    describe() const
    {
        return "is in [" + internal::shown(m_low) + ", " +
               internal::shown(m_high) + "]";
    }

private:
    X m_low;   // the low bound
    X m_high;  // the high bound
};

/**
 * @brief A value from `_low` to `_high`, both included.
 *
 * @param[in] _low   the low bound, copied.
 * @param[in] _high  the high bound, copied.
 * @return the matcher.
 */
template<typename X>
inline
DTestInRange<internal::DTestHeld<X>>
in_range(
    const X& _low,
    const X& _high
)
{
    return DTestInRange<internal::DTestHeld<X>>(_low,
                                                _high);
}

// 2.3    Strings
//------------------------------------------------------------------------------
// DTestTextMatch
//   class: a string as c/test_match.h's D_TEST_STR_* says, or, for
// contains, a container holding an element equal to the needle.
template<typename X>
class DTestTextMatch
{
public:
    DTestTextMatch(
        const X& _needle,
        int      _how
    )
        : m_needle(_needle),
          m_how(_how)
    {}

    /**
     * @brief A string, by d_test_str_is.
     *
     * @param[in] _value  the string.
     * @return `true` when it matches as the matcher's kind says.
     */
    template<typename T>
    typename std::enable_if<internal::DTestIsText<T>::value,
                            bool>::type
    matches(
        const T& _value
    ) const
    {
        return d_test_str_is(m_how,
                             internal::test_text(_value),
                             internal::test_text(m_needle));
    }

    /**
     * @brief A container, holding an element == the needle.
     *
     * @param[in] _value  the container.
     * @return `true` when an element is equal to the needle.
     */
    template<typename T>
    typename std::enable_if<( (!internal::DTestIsText<T>::value) &&
                              (internal::DTestIsRange<T>::value) ),
                            bool>::type
    matches(
        const T& _value
    ) const
    {
        // each element, against the needle
        for (const auto& element : _value)
        {
            if (internal::DTestOp<D_TEST_OP_EQ>::apply(element,
                                                       m_needle))
            {
                return true;
            }
        }

        return false;
    }

    /**
     * @brief "contains", "starts with", "ends with" or "matches", and the
     *        needle.
     *
     * @return the words, for a failure's message.
     */
    std::string
    describe() const
    {
        static const char* const verbs[] = { "contains", "starts with",
                                             "ends with", "matches" };

        return std::string(verbs[( (m_how >= 0) &&
                                   (m_how <= D_TEST_STR_GLOB) ) ? m_how
                                                                : 3]) +
               " " + internal::shown(m_needle);
    }

private:
    X   m_needle;  // what it holds, or its pattern
    int m_how;     // D_TEST_STR_*
};

/**
 * @brief A string holding `_needle`, or a container holding an element
 *        equal to it.
 *
 * @param[in] _needle  the string or the element, copied.
 * @return the matcher.
 */
template<typename X>
inline
DTestTextMatch<internal::DTestHeld<X>>
contains(
    const X& _needle
)
{
    return DTestTextMatch<internal::DTestHeld<X>>(_needle,
                                                  D_TEST_STR_CONTAINS);
}

/**
 * @brief A string starting with `_prefix`.
 *
 * @param[in] _prefix  the prefix, copied.
 * @return the matcher.
 */
template<typename X>
inline
DTestTextMatch<internal::DTestHeld<X>>
starts_with(
    const X& _prefix
)
{
    return DTestTextMatch<internal::DTestHeld<X>>(_prefix,
                                                  D_TEST_STR_STARTS);
}

/**
 * @brief A string ending with `_suffix`.
 *
 * @param[in] _suffix  the suffix, copied.
 * @return the matcher.
 */
template<typename X>
inline
DTestTextMatch<internal::DTestHeld<X>>
ends_with(
    const X& _suffix
)
{
    return DTestTextMatch<internal::DTestHeld<X>>(_suffix,
                                                  D_TEST_STR_ENDS);
}

/**
 * @brief A string a glob matches whole (d_test_glob).
 *
 * @param[in] _pattern  the glob, copied.
 * @return the matcher.
 */
template<typename X>
inline
DTestTextMatch<internal::DTestHeld<X>>
matches_glob(
    const X& _pattern
)
{
    return DTestTextMatch<internal::DTestHeld<X>>(_pattern,
                                                  D_TEST_STR_GLOB);
}

// 2.4    Containers
//------------------------------------------------------------------------------
// DTestSize
//   class: a container or string of a size; `empty` says "is empty".
class DTestSize
{
public:
    DTestSize(
        std::size_t _size,
        bool        _empty
    )
        : m_size(_size),
          m_empty(_empty)
    {}

    /**
     * @brief Whether the value has the size.
     *
     * @param[in] _value  the container or string.
     * @return `true` when its size is the matcher's.
     */
    template<typename T>
    bool
    matches(
        const T& _value
    ) const
    {
        return (internal::test_size(_value) == m_size);
    }

    /**
     * @brief "is empty" or "has size N".
     *
     * @return the words, for a failure's message.
     */
    std::string
    describe() const
    {
        return (m_empty) ? std::string("is empty")
                         : "has size " + internal::shown(m_size);
    }

private:
    std::size_t m_size;   // the size
    bool        m_empty;  // said as empty
};

/**
 * @brief A container or string with no element.
 *
 * @return the matcher.
 */
inline
DTestSize
is_empty()
{
    return DTestSize(0u,
                     true);
}

/**
 * @brief A container or string of `_size` elements.
 *
 * @param[in] _size  the elements it has.
 * @return the matcher.
 */
inline
DTestSize
size_is(
    std::size_t _size
)
{
    return DTestSize(_size,
                     false);
}

// DTestEach
//   class: a container every element of which matches a matcher.
template<typename M>
class DTestEach
{
public:
    explicit
    DTestEach(
        const M& _matcher
    )
        : m_matcher(_matcher)
    {}

    /**
     * @brief Whether every element matches.
     *
     * @param[in] _value  the container.
     * @return `true` when no element fails to match; so also for an empty one.
     */
    template<typename T>
    bool
    matches(
        const T& _value
    ) const
    {
        // each element
        for (const auto& element : _value)
        {
            if (!m_matcher.matches(element))
            {
                return false;
            }
        }

        return true;
    }

    /**
     * @brief "each (MATCHER)".
     *
     * @return the words, for a failure's message.
     */
    std::string
    describe() const
    {
        return "each (" + m_matcher.describe() + ")";
    }

private:
    M m_matcher;  // what every element matches
};

/**
 * @brief A container every element of which matches `_matcher`.
 *
 * @param[in] _matcher  what every element matches, copied.
 * @return the matcher.
 */
template<typename M>
inline
DTestEach<M>
each(
    const M& _matcher
)
{
    return DTestEach<M>(_matcher);
}

// DTestElements
//   class: a container whose elements, in order, equal those given.
template<typename X>
class DTestElements
{
public:
    explicit
    DTestElements(
        std::initializer_list<X> _elements
    )
        : m_elements(_elements.begin(),
                     _elements.end())
    {}

    /**
     * @brief Whether the elements are those, in order.
     *
     * @param[in] _value  the container.
     * @return `true` when it has as many elements, each equal to its own.
     */
    template<typename T>
    bool
    matches(
        const T& _value
    ) const
    {
        std::size_t at = 0;

        // each element, against the next one given
        for (const auto& element : _value)
        {
            if ( (at >= m_elements.size()) ||
                 (!internal::DTestOp<D_TEST_OP_EQ>::apply(element,
                                                          m_elements[at])) )
            {
                return false;
            }

            ++at;
        }

        return (at == m_elements.size());
    }

    /**
     * @brief "has elements {A, B, ...}".
     *
     * @return the words, for a failure's message.
     */
    std::string
    describe() const
    {
        std::string text = "has elements {";

        // each element, shown
        for (std::size_t i = 0; i < m_elements.size(); ++i)
        {
            text += ( (i == 0u) ? "" : ", " ) +
                    internal::test_shown(m_elements[i]);
        }

        return text + "}";
    }

private:
    std::vector<X> m_elements;  // the elements, in order
};

/**
 * @brief A container whose elements, in order, equal `_first` and the rest.
 *
 * @param[in] _first  the first element, copied.
 * @param[in] _rest   the others, in order, copied.
 * @return the matcher.
 */
template<typename X,
         typename... Rest>
inline
DTestElements<internal::DTestHeld<X>>
elements_are(
    const X&       _first,
    const Rest&... _rest
)
{
    return DTestElements<internal::DTestHeld<X>>(
        { static_cast<internal::DTestHeld<X>>(_first),
          static_cast<internal::DTestHeld<X>>(_rest)... });
}

// 2.5    Matchers together
//------------------------------------------------------------------------------
// DTestBoth
//   class: two matchers, both of which match (`All`), or either of which.
template<typename A,
         typename B,
         bool     All>
class DTestBoth
{
public:
    DTestBoth(
        const A& _a,
        const B& _b
    )
        : m_a(_a),
          m_b(_b)
    {}

    /**
     * @brief Whether both, or either, match.
     *
     * @param[in] _value  the value.
     * @return `true` when the matchers together match it.
     */
    template<typename T>
    bool
    matches(
        const T& _value
    ) const
    {
        return (All) ? ( (m_a.matches(_value)) &&
                         (m_b.matches(_value)) )
                     : ( (m_a.matches(_value)) ||
                         (m_b.matches(_value)) );
    }

    /**
     * @brief "(A) and (B)", or "or".
     *
     * @return the words, for a failure's message.
     */
    std::string
    describe() const
    {
        return "(" + m_a.describe() + ((All) ? ") and (" : ") or (") +
               m_b.describe() + ")";
    }

private:
    A m_a;  // the first
    B m_b;  // the second
};

/**
 * @brief One matcher alone.
 *
 * @param[in] _matcher  the matcher.
 * @return a copy of it.
 */
template<typename M>
inline
M
all_of(
    const M& _matcher
)
{
    return _matcher;
}

/**
 * @brief Matchers every one of which matches.
 *
 * @param[in] _first   a matcher, copied.
 * @param[in] _second  another, copied.
 * @param[in] _rest    the others, copied.
 * @return the matcher.
 */
template<typename M,
         typename N,
         typename... Rest>
inline
auto
all_of(
    const M&       _first,
    const N&       _second,
    const Rest&... _rest
) -> DTestBoth<M, decltype(all_of(_second, _rest...)), true>
{
    return DTestBoth<M, decltype(all_of(_second, _rest...)), true>(
        _first,
        all_of(_second,
               _rest...));
}

/**
 * @brief One matcher alone.
 *
 * @param[in] _matcher  the matcher.
 * @return a copy of it.
 */
template<typename M>
inline
M
any_of(
    const M& _matcher
)
{
    return _matcher;
}

/**
 * @brief Matchers one of which matches.
 *
 * @param[in] _first   a matcher, copied.
 * @param[in] _second  another, copied.
 * @param[in] _rest    the others, copied.
 * @return the matcher.
 */
template<typename M,
         typename N,
         typename... Rest>
inline
auto
any_of(
    const M&       _first,
    const N&       _second,
    const Rest&... _rest
) -> DTestBoth<M, decltype(any_of(_second, _rest...)), false>
{
    return DTestBoth<M, decltype(any_of(_second, _rest...)), false>(
        _first,
        any_of(_second,
               _rest...));
}

// DTestNot
//   class: a matcher that does not match.
template<typename M>
class DTestNot
{
public:
    explicit
    DTestNot(
        const M& _matcher
    )
        : m_matcher(_matcher)
    {}

    /**
     * @brief Whether the matcher does not match.
     *
     * @param[in] _value  the value.
     * @return `true` when the matcher does not match it.
     */
    template<typename T>
    bool
    matches(
        const T& _value
    ) const
    {
        return !m_matcher.matches(_value);
    }

    /**
     * @brief "not (MATCHER)".
     *
     * @return the words, for a failure's message.
     */
    std::string
    describe() const
    {
        return "not (" + m_matcher.describe() + ")";
    }

private:
    M m_matcher;  // what it does not match
};

/**
 * @brief A value `_matcher` does not match; named not_, as not is C++'s.
 *
 * @param[in] _matcher  what the value does not match, copied.
 * @return the matcher.
 */
template<typename M>
inline
DTestNot<M>
not_(
    const M& _matcher
)
{
    return DTestNot<M>(_matcher);
}


//==============================================================================
// 3.  CHECK MACROS
//==============================================================================

// 3.1    Recording
//------------------------------------------------------------------------------
NS_INTERNAL

    /**
     * @brief Records a matcher's check: the value shown beside what the
     *        matcher wanted, when the run will keep them.
     *
     * @warning Allocates.
     *
     * @param[in,out] _suite         the suite, or `nullptr`.
     * @param[in]     _value         the value.
     * @param[in]     _matcher       the matcher.
     * @param[in]     _value_text    the value, as written.
     * @param[in]     _matcher_text  the matcher, as written.
     * @param[in]     _file          the source file.
     * @param[in]     _line          the source line.
     * @return whether it matched.
     */
    template<typename T,
             typename M>
    inline
    bool
    check_match(
        dj_test_suite* _suite,
        const T&       _value,
        const M&       _matcher,
        const char*    _value_text,
        const char*    _matcher_text,
        const char*    _file,
        int            _line
    )
    {
        const bool        result = _matcher.matches(_value);
        const std::string wanted = _matcher.describe();
        const std::string text   = std::string(_value_text) + " " + wanted;

        // values the run would throw away are not shown
        if (!d_test_suite_wants_values(_suite,
                                       result))
        {
            return d_test_suite_check_values(_suite,
                                             result,
                                             text.c_str(),
                                             nullptr,
                                             _file,
                                             _line);
        }

        const std::string          left   = test_shown(_value);
        const dj_test_check_values values =
        {
            D_TEST_OP_NONE,
            D_TEST_VALUE_INT,
            _value_text,
            _matcher_text,
            left.c_str(),
            wanted.c_str()
        };

        return d_test_suite_check_values(_suite,
                                         result,
                                         text.c_str(),
                                         &values,
                                         _file,
                                         _line);
    }

NS_END  // internal

NS_END  // test
NS_END  // djinterp

// 3.2    D_TEST_CHECK_MATCH
//------------------------------------------------------------------------------
// D_TEST_CHECK_MATCH
//   macro: a check against _suite that _value matches _matcher; its value
// is whether it did.
#define D_TEST_CHECK_MATCH(_suite, _value, _matcher)                          \
    ::djinterp::test::internal::check_match((_suite),                         \
                                            (_value),                         \
                                            (_matcher),                       \
                                            #_value,                          \
                                            #_matcher,                        \
                                            __FILE__,                         \
                                            __LINE__)

// 3.3    D_TEST_EXPECT_MATCH
//------------------------------------------------------------------------------
// D_TEST_EXPECT_MATCH
//   macro: D_TEST_CHECK_MATCH in a spec test, going on after a failure.
#define D_TEST_EXPECT_MATCH(_value, _matcher)                                 \
    D_TEST_CHECK_MATCH(nullptr,                                               \
                       _value,                                                \
                       _matcher)

// 3.4    D_TEST_REQUIRE_MATCH
//------------------------------------------------------------------------------
// D_TEST_REQUIRE_MATCH
//   macro: D_TEST_EXPECT_MATCH, returning false from the test when it fails.
#define D_TEST_REQUIRE_MATCH(_value, _matcher)                                \
    D_INTERNAL_TEST_REQUIRED(D_TEST_EXPECT_MATCH(_value,                      \
                                                 _matcher))

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TEST_MATCH_HPP
