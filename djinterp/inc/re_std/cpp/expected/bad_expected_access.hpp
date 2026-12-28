/*******************************************************************************
* djinterp [re_std]                                      bad_expected_access.hpp
*
* bad_expected_access exception header:
*   Provides the exception family thrown by expected<T, E>::value() when
* the expected holds no value. Mirrors C++23 std::bad_expected_access:
*
*     bad_expected_access<void>      - abstract base, no payload
*     bad_expected_access<E>         - carries the unexpected E value
*
*   The base class follows the exception setting:
*     exceptions on  -> inherits std::exception, as [expected.bad.void]
*                       specifies (not std::bad_cast, which a catch of
*                       bad_cast would wrongly take)
*     exceptions off -> standalone (no base, non-virtual what())
*
*   bad_expected_access<E> is what user code catches when a specific
* error type is involved; catching bad_expected_access<void>& catches
* any expected access failure regardless of E.
*
* HOW TO USE
* ----------
*   Include this header for re_std::bad_expected_access, part of re_std's
* <expected>.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The language level config.hpp finds
* chooses what it declares.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/re_std/cpp/expected/bad_expected_access.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.05.19
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  CONDITIONAL INCLUDES
    --------------------
1.  BAD_EXPECTED_ACCESS<void>  (base class)
    ---------------------------------------
2.  BAD_EXPECTED_ACCESS<E>  (carries the error payload)
    ---------------------------------------------------
*/

#ifndef RE_STD_EXPECTED_BAD_EXPECTED_ACCESS_HPP
#define RE_STD_EXPECTED_BAD_EXPECTED_ACCESS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

// levels: C++98 and up, as expected is. The void base is written for
// both; the derived class's ref-qualified accessors are C++11's, and below
// C++11 it takes and hands back its error by copy.

//==============================================================================
// 0.  CONDITIONAL INCLUDES
//==============================================================================

#if RE_STD_HAS_EXCEPTIONS
    // std
    #include <exception>  // exception
#else
    // std
    #include <cstdlib>  // abort
#endif


namespace re_std
{

// forward declarations
template<typename E = void>
class bad_expected_access;  // defined in 2; specialized for void in 1


//==============================================================================
// 1.  BAD_EXPECTED_ACCESS<void>  (base class)
//==============================================================================

#if RE_STD_HAS_EXCEPTIONS

// bad_expected_access<void>
//   class: the base of every bad_expected_access<E>: an exception whose what()
// names the access.
template<>
class bad_expected_access<void> : public std::exception
{
protected:
    /**
     * @brief Makes the base; protected, as only bad_expected_access<E> is
     *        thrown.
     */
    bad_expected_access() RE_STD_NOEXCEPT
    {}

    /**
     * @brief Copies the base; protected.
     */
    bad_expected_access(
        bad_expected_access const&
    ) RE_STD_NOEXCEPT
    {}

    /**
     * @brief Copy-assigns the base; protected.
     *
     * @return *this.
     */
    bad_expected_access& operator=(
        bad_expected_access const&
    ) RE_STD_NOEXCEPT
    {
        return *this;
    }
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    /**
     * @brief Destroys the base: noexcept, overriding std::exception's
     *        destructor (C++11 and later).
     */
    ~bad_expected_access() RE_STD_NOEXCEPT override
    {}
#else
    /**
     * @brief Destroys the base: throw(), as std::exception's destructor is at
     *        C++98.
     */
    ~bad_expected_access() throw()
    {}
#endif
public:
    /**
     * @brief Describes the error.
     *
     * @return a static string: "bad expected access".
     */
    const char*
    what() const RE_STD_NOEXCEPT
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
        override
#else
        throw()
#endif
    {
        return "bad expected access";
    }
};

#else

// bad_expected_access<void>
//   class: the base of every bad_expected_access<E>, where exceptions are off:
// not derived from std::exception.
template<>
class bad_expected_access<void>
{
protected:
    /**
     * @brief Makes the base; protected, as only bad_expected_access<E> is
     *        thrown.
     */
    bad_expected_access() RE_STD_NOEXCEPT
    {}

    /**
     * @brief Copies the base; protected.
     */
    bad_expected_access(
        bad_expected_access const&
    ) RE_STD_NOEXCEPT
    {}

    /**
     * @brief Copy-assigns the base; protected.
     *
     * @return *this.
     */
    bad_expected_access& operator=(
        bad_expected_access const&
    ) RE_STD_NOEXCEPT
    {
        return *this;
    }

    /**
     * @brief Destroys the base.
     */
    ~bad_expected_access()
    {}
public:
    /**
     * @brief Describes the error. This form, where exceptions are off, has no
     *        std::exception base.
     *
     * @return a static string: "bad expected access".
     */
    const char* what() const RE_STD_NOEXCEPT
    {
        return "bad expected access";
    }
};

#endif  // RE_STD_HAS_EXCEPTIONS


//==============================================================================
// 2.  BAD_EXPECTED_ACCESS<E>  (carries the error payload)
//==============================================================================

// bad_expected_access<E>
//   class: thrown by expected<T, E>::value() when *this holds no
// value. Carries a copy of the unexpected error so the catch site
// can inspect it via .error().
// inherits: bad_expected_access<void>.
template<typename E>
class bad_expected_access : public bad_expected_access<void>
{
public:
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    /**
     * @brief Makes the exception, holding the error _e, moved in.
     *
     * @param[in] _e  the error.
     */
    explicit
    bad_expected_access(
        E _e
    )
        : m_error(static_cast<E&&>(_e))
    {}

    /**
     * @brief Returns the error held.
     *
     * @return a reference to it.
     */
    E& error() & RE_STD_NOEXCEPT
    {
        return m_error;
    }

    /**
     * @brief Returns the error held, through a const exception.
     *
     * @return a const reference to it.
     */
    E const& error() const & RE_STD_NOEXCEPT
    {
        return m_error;
    }

    /**
     * @brief Returns the error held, to move out of an rvalue exception.
     *
     * @return an rvalue reference to it.
     */
    E&& error() && RE_STD_NOEXCEPT
    {
        return static_cast<E&&>(m_error);
    }

    /**
     * @brief Returns the error held, through a const rvalue exception; seldom
     *        useful, but standard.
     *
     * @return a const rvalue reference to it.
     */
    E const&& error() const && RE_STD_NOEXCEPT
    {
        return static_cast<E const&&>(m_error);
    }
#else
    /**
     * @brief Makes the exception, holding a copy of the error _e (C++98/03).
     *
     * @param[in] _e  the error.
     */
    explicit
    bad_expected_access(
        const E& _e
    )
        : m_error(_e)
    {}

    /**
     * @brief Destroys the exception, throw() as its base's is, which C++98
     *        checks: an implicit destructor would take E's looser
     *        specification.
     */
    ~bad_expected_access() throw()
    {}

    /**
     * @brief Returns the error held (C++98/03).
     *
     * @return a reference to it.
     */
    E& error() RE_STD_NOEXCEPT
    {
        return m_error;
    }

    /**
     * @brief Returns the error held, through a const exception (C++98/03).
     *
     * @return a const reference to it.
     */
    E const& error() const RE_STD_NOEXCEPT
    {
        return m_error;
    }
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

private:
    E m_error;
};


//==============================================================================
// 3.  THROWN
//==============================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

namespace internal
{

    /**
     * @brief Throws bad_expected_access of an Error; aborts where exceptions
     *        are off.
     *
     * @param[in] _error  what the error is made of, forwarded.
     */
    template<typename Error,
             typename Given>
    [[noreturn]]
    inline
    void
    throw_bad_expected_access(
        Given&& _error
    )
    {
    #if RE_STD_HAS_EXCEPTIONS
        throw bad_expected_access<Error>(static_cast<Given&&>(_error));
    #else
        (void)_error;
        std::abort();
    #endif
    }

}  // internal

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


}  // re_std


#endif  // RE_STD_EXPECTED_BAD_EXPECTED_ACCESS_HPP
