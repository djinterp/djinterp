/*******************************************************************************
* djinterp [filesys]                                             file_common.hpp
*
* Common base for the C++ filesystem layer - the C++ counterpart to the C
* file_common.h, which it derives from.
*   Every file_*.hpp module includes this one, directly or transitively, for
* the shared foundation: the framework prelude (namespace and the D_*
* qualifier kit), the C common's shared types and constants, and
* djinterp::DError, the failure channel the whole layer reports through.
*   DError is deliberately small. It wraps an errno-style int and nothing more,
* because that is all the c/filesys modules produce: they report through errno
* (D_INTERNAL_FILE_SET_ERR sets it), not through a d_error type - there is
* none to wrap. `DError` gives that raw int a name, a message and a success
* test, so a C++ caller is not passing a bare `int& out` around and
* remembering which sign means trouble.
*   There is NO operator bool. `if (ec)` reads as either "if error" or "if ok"
* depending on who wrote it, and the filesys methods already carry success in
* their return value - so `DError` answers only the unambiguous question,
* failed().
*
* HOW TO USE
* ----------
*   Include a module's header (file_path.hpp, file_stream.hpp, ...): each
* includes this one. Include it alone for DError and the D_* portability kit.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. cfg_file_common.h's knobs reach it
* through file_common.h.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/filesys/file_common.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.18
*                                                            revised: 2026.12.31
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ERROR
    -----
    1.  Error codes
         1.  DError
    2.  Comparison
*/

#ifndef DJINTERP_FILESYS_FILE_COMMON_HPP
#define DJINTERP_FILESYS_FILE_COMMON_HPP 1

// std
#include <cerrno>   // errno
#include <cstring>  // std::strerror
// djinterp
#include "../djinterp.hpp"                // framework root
#include "../../c/filesys/file_common.h"  // the C common this layer builds on


NS_DJINTERP


//==============================================================================
// 1.  ERROR
//==============================================================================

// 1.1    Error codes
//------------------------------------------------------------------------------
// 1.1.1
// DError
//   class: a typed carrier for an errno-style code; value() == 0 is success.
class DError
{
public:
    /**
     * @brief Constructs the success value - no error.
     */
    DError(void)
        : m_code(0)
    {}

    /**
     * @brief Constructs an error carrying a specific errno-style code.
     *
     * @param[in] _code  the code; 0 means success.
     */
    explicit
    DError(
        int _code
    )
        : m_code(_code)
    {}

    /**
     * @brief Reports the raw code.
     *
     * @return 0 for success; anything else is an errno value suitable for
     *         strerror.
     */
    int value(void) const
    {
        return m_code;
    }

    /**
     * @brief Reports whether this carries a failure.
     *
     * @note The name is the whole point: there is no bool conversion to be
     *       read backwards.
     *
     * @return true for any non-zero code.
     */
    bool failed(void) const
    {
        return m_code != 0;
    }

    /**
     * @brief Reports the human-readable text for the code.
     *
     * @note The text is std::strerror's (strerror_s's, in a buffer of the
     *       thread's own, under the Microsoft runtime), in a buffer the C
     *       library may reuse: a later message(), or strerror on any thread,
     *       can overwrite it, so copy it to keep it.
     *
     * @return the platform's message; never `NULL`, since strerror answers
     *         unknown codes too.
     */
    const char* message(void) const
    {
#if D_ENV_COMPILER_MSVC_FAMILY
        // the Microsoft runtime deprecates strerror (an error under /sdl);
        // MSVC builds C++14 and up, so the buffer can be thread_local
        static thread_local char text[256];

        if (::strerror_s(text,
                         sizeof(text),
                         m_code) != 0)
        {
            text[0] = '\0';
        }

        return text;
#else
        return std::strerror(m_code);
#endif
    }

    /**
     * @brief Resets this to success.
     */
    void clear(void)
    {
        m_code = 0;

        return;
    }

    /**
     * @brief Sets a specific code, for the filesys methods that know the exact
     *        reason (EBADF on a closed handle, EINVAL on an invalid path)
     *        without a live errno to read.
     *
     * @param[in] _code  the code; 0 means success.
     */
    void assign(
        int _code
    )
    {
        m_code = _code;

        return;
    }

    /**
     * @brief Captures the live errno.
     *
     * @note The filesys methods call this the instant a C call has failed,
     *       before anything else can overwrite errno.
     *
     * @return an error carrying the current errno.
     */
    static
    DError from_errno(void)
    {
        return DError(errno);
    }

private:
    int m_code;
};

// 1.2    Comparison
//------------------------------------------------------------------------------
/**
 * @brief Compares two errors by code, so `ec == DError()` is a success test
 *        and two failures with the same errno are equal.
 *
 * @param[in] _a  the first error.
 * @param[in] _b  the second error.
 * @return true when the codes match.
 */
inline
bool
operator==(
    const DError& _a,
    const DError& _b
)
{
    return _a.value() == _b.value();
}

/**
 * @brief The negation of operator==.
 *
 * @param[in] _a  the first error.
 * @param[in] _b  the second error.
 * @return true when the codes differ.
 */
inline
bool
operator!=(
    const DError& _a,
    const DError& _b
)
{
    return !(_a == _b);
}

NS_END  // djinterp


#endif  // DJINTERP_FILESYS_FILE_COMMON_HPP
