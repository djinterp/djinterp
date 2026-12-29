/*******************************************************************************
* djinterp [test]                                               test_pattern.hpp
*
* Patterns for the C++ face: a matcher, for test_match.hpp's
* D_TEST_EXPECT_MATCH, that a string meets a script of directives, as the C
* face's D_TEST_EXPECT_MATCHES has it (c/test_pattern.h: CHECK, CHECK-NEXT,
* CHECK-SAME, CHECK-NOT, CHECK-DAG, CHECK-EMPTY, CHECK-COUNT-n, CHECK-LABEL,
* {{regex}} and [[NAME:regex]]).
*   matches_patterns(patterns) takes the patterns as a string, and
* matches_patterns_in(path) reads them from a file as the value is matched;
* each takes a dj_test_pattern_options too. A failure's description says the
* fault, the directive by its line in the patterns and the text's line it
* went by. The C face's macros take a dj_test_text from C++ as from C.
*   The checks are djinterp_c_test_text's: a program that uses them links it.
*
* HOW TO USE
* ----------
*     D_TEST_EXPECT_MATCH(router.report(),
*                         matches_patterns("CHECK: ports: [[N:[0-9]+]]\n"
*                                          "CHECK-NEXT: eth0 up\n"
*                                          "CHECK-NOT: down\n"));
*     D_TEST_EXPECT_MATCH(log_text, matches_patterns_in("router.chk"));
*
* OPTIONS
* -------
*   A check's own, dj_test_pattern_options (c/test_pattern.h), given to
* either function.
*
* CONFIGURATION
* -------------
*   The C face's knobs (cfg_test_pattern.h) give the options' defaults.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/test_pattern.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE MATCHER
    -----------
    1.  DTestPatterns
    2.  matches_patterns
*/

#ifndef DJINTERP_TEST_PATTERN_HPP
#define DJINTERP_TEST_PATTERN_HPP 1

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../../../env/env.h"         // D_ENV_LANG_*
#include "../c/test_pattern.h"        // d_test_pattern_match
#include "./test_match.hpp"           // test_text, D_TEST_EXPECT_MATCH

// C++11 and later: below it, the C checks are the checks
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstring>   // std::strlen, std::memset
#include <fstream>   // std::ifstream
#include <iterator>  // std::istreambuf_iterator
#include <string>    // std::string
#include <utility>   // std::move


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  THE MATCHER
//==============================================================================

// 1.1    DTestPatterns
//------------------------------------------------------------------------------
// DTestPatterns
//   class: a string that meets its patterns, given or read from a file as it
// is matched; it keeps the last match's result for its description.
class DTestPatterns
{
public:
    DTestPatterns(
        std::string                           _patterns,
        bool                                  _from_file,
        const dj_test_pattern_options*        _options
    )
        : m_patterns(std::move(_patterns)),
          m_from_file(_from_file),
          m_options(),
          m_result()
    {
        d_test_pattern_options_init(&m_options);

        if (_options != nullptr)
        {
            m_options = *_options;
        }
    }

    /**
     * @brief Whether a string meets the patterns.
     *
     * @param[in] _value  the string.
     * @return whether it does; describe() then says why not.
     */
    template<typename T>
    typename std::enable_if<internal::DTestIsText<T>::value,
                            bool>::type
    matches(
        const T& _value
    ) const
    {
        const char* const text = internal::test_text(_value);
        std::string       patterns;

        std::memset(&m_result,
                    0,
                    sizeof(m_result));

        // the patterns' file, read as the value is matched
        if (m_from_file)
        {
            std::ifstream in(m_patterns.c_str(),
                             std::ios::in | std::ios::binary);

            if (!in)
            {
                m_result.outcome = D_TEST_PATTERN_NO_TEXT;
                m_result.kind    = D_TEST_PATTERN_NONE;
                set_why("the patterns' file " + m_patterns +
                        " could not be read");

                return false;
            }

            patterns.assign(std::istreambuf_iterator<char>(in),
                            std::istreambuf_iterator<char>());
        }

        const std::string& script = (m_from_file) ? patterns : m_patterns;

        // no string at all
        if (text == nullptr)
        {
            m_result.outcome = D_TEST_PATTERN_NO_TEXT;
            m_result.kind    = D_TEST_PATTERN_NONE;
            set_why("no text");

            return false;
        }

        return d_test_pattern_match(text,
                                    std::strlen(text),
                                    script.data(),
                                    script.size(),
                                    &m_options,
                                    &m_result);
    }

    /**
     * @brief "meets its patterns", and the last match's fault after it.
     *
     * @return its description.
     */
    std::string
    describe() const
    {
        std::string said = (m_from_file) ? "meets the patterns in " +
                                               m_patterns
                                         : std::string("meets its patterns");

        if (m_result.why[0] != '\0')
        {
            said += " (";
            said += m_result.why;
            said += ")";
        }

        return said;
    }

    /**
     * @brief The last match's result.
     *
     * @return the result, which the next match replaces.
     */
    const dj_test_pattern_result&
    result() const
    {
        return m_result;
    }

private:
    /**
     * @brief Puts words in the result, cut to fit.
     *
     * @param[in] _why  the words.
     */
    void
    set_why(
        const std::string& _why
    ) const
    {
        const std::size_t room = sizeof(m_result.why) - 1u;
        const std::size_t n    = (_why.size() < room) ? _why.size() : room;

        _why.copy(m_result.why,
                  n);
        m_result.why[n] = '\0';

        return;
    }

    std::string                    m_patterns;   // the patterns, or their file
    bool                           m_from_file;  // whether m_patterns is a path
    dj_test_pattern_options        m_options;    // how they are read
    mutable dj_test_pattern_result m_result;     // the last match's
};

// 1.2    matches_patterns
//------------------------------------------------------------------------------
/**
 * @brief A string meeting `_patterns`, read with the knobs' options.
 *
 * @param[in] _patterns  the patterns, copied.
 * @return the matcher.
 */
inline
DTestPatterns
matches_patterns(
    const std::string& _patterns
)
{
    return DTestPatterns(_patterns,
                         false,
                         nullptr);
}

/**
 * @brief A string meeting `_patterns`, read with `_options`.
 *
 * @param[in] _patterns  the patterns, copied.
 * @param[in] _options   how they are read, copied.
 * @return the matcher.
 */
inline
DTestPatterns
matches_patterns(
    const std::string&             _patterns,
    const dj_test_pattern_options& _options
)
{
    return DTestPatterns(_patterns,
                         false,
                         &_options);
}

/**
 * @brief A string meeting the patterns in the file `_path`, read as it is
 *        matched, with the knobs' options.
 *
 * @param[in] _path  the patterns' file.
 * @return the matcher.
 */
inline
DTestPatterns
matches_patterns_in(
    const std::string& _path
)
{
    return DTestPatterns(_path,
                         true,
                         nullptr);
}

/**
 * @brief matches_patterns_in, read with `_options`.
 *
 * @param[in] _path     the patterns' file.
 * @param[in] _options  how they are read, copied.
 * @return the matcher.
 */
inline
DTestPatterns
matches_patterns_in(
    const std::string&             _path,
    const dj_test_pattern_options& _options
)
{
    return DTestPatterns(_path,
                         true,
                         &_options);
}

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TEST_PATTERN_HPP
