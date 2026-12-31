/*******************************************************************************
* re_std [random]                                              random_device.hpp
*
* The class random_device:
*   Numbers from the operating system's own source, for a seed no one can
* foretell; not an engine, and slower than one.
*
*   WHERE THEY COME FROM is what the system offers without its headers: the
* device /dev/urandom on Unix and its kin - Linux, macOS, the BSDs, Android,
* Cygwin - and the C runtime's rand_s on Windows, which asks the system each
* time. mingw's own std::random_device long gave the same numbers in every run;
* this one does not go through it. A system that is neither has no random_device
* here, and RE_STD_HAS_RANDOM_DEVICE is 0.
*
*   A TOKEN NAMES THE DEVICE on Unix: "/dev/urandom", which is the default,
* "default", which means the same, or "/dev/random". On Windows every token is
* taken, and means nothing. Another token, or a device that cannot be read, is a
* re_std::runtime_error; with exceptions off, the end of the program. It is
* taken as a view, so that a re_std::string, a std::string and a literal all do.
*
* HOW TO USE
* ----------
*   Include this header for re_std::random_device, part of re_std's <random>.
*
*     re_std::random_device device;
*     re_std::mt19937       engine(device());
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   RE_STD_HAS_RANDOM_DEVICE  1 where there is a source. Define it as 0 before
* the first include to leave the class out.
*
*
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/random/random_device.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE SOURCE
    ----------
2.  RANDOM_DEVICE
    -------------
*/

#ifndef RE_STD_RANDOM_DEVICE_HPP
#define RE_STD_RANDOM_DEVICE_HPP 1

// re_std
#include "../../config.hpp"                   // RE_STD_* configuration
#include "../limits/numeric_limits.hpp"       // numeric_limits
#include "../stdexception/runtime_error.hpp"  // runtime_error
#include "../string_view/string_view_compare.hpp"   // operator==
#include "../string_view/string_view_typedefs.hpp"  // string_view


//==============================================================================
// 1.  THE SOURCE
//==============================================================================

// RE_STD_HAS_RANDOM_DEVICE
//   constant: 1 where re_std knows a source of numbers.
#ifndef RE_STD_HAS_RANDOM_DEVICE
    #if ( defined(_WIN32)      ||                                              \
          defined(__unix__)    ||                                              \
          defined(__unix)      ||                                              \
          defined(__APPLE__)   ||                                              \
          defined(__CYGWIN__)  ||                                              \
          defined(__HAIKU__) )
        #define RE_STD_HAS_RANDOM_DEVICE 1
    #else
        #define RE_STD_HAS_RANDOM_DEVICE 0
    #endif
#endif  // RE_STD_HAS_RANDOM_DEVICE

#if RE_STD_HAS_RANDOM_DEVICE

// std
#include <cstdio>   // fopen, fread, setvbuf, fclose
#include <cstdlib>  // abort, rand_s

// rand_s
//   function: the C runtime's: a number from the system, and 0 if all went
// well. The runtime's header declares it only where _CRT_RAND_S was defined
// before the header was first read, which is too late to ask for here.
#if ( defined(_WIN32)       &&                                                 \
      !defined(__CYGWIN__)  &&                                                 \
      !defined(_CRT_RAND_S) )
    extern "C" int __cdecl rand_s(unsigned int*);
#endif

namespace re_std
{


//==============================================================================
// 2.  RANDOM_DEVICE
//==============================================================================

// random_device
//   class: the system's source of numbers.
class random_device
{
public:
    // result_type
    //   type: what a draw gives.
    typedef unsigned int result_type;

    /**
     * @brief Finds the least number the device gives.
     *
     * @return 0.
     */
    static RE_STD_CONSTEXPR
    result_type
    (min)() RE_STD_NOEXCEPT
    {
        return 0u;
    }

    /**
     * @brief Finds the largest number the device gives.
     *
     * @return the type's largest.
     */
    static RE_STD_CONSTEXPR
    result_type
    (max)() RE_STD_NOEXCEPT
    {
        return (numeric_limits<result_type>::max)();
    }

    /**
     * @brief Opens the system's source.
     *
     * @throws re_std::runtime_error if it cannot be opened.
     */
    random_device()
        : m_file(RE_STD_NULLPTR)
    {
        open("/dev/urandom");
    }

    /**
     * @brief Opens a source by name.
     *
     * @param[in] _token  the name.
     * @throws re_std::runtime_error if there is none of that name, or it cannot
     *         be opened.
     */
    explicit
    random_device(
        string_view _token
    )
        : m_file(RE_STD_NULLPTR)
    {
        open(_token);
    }

    /**
     * @brief Closes the source.
     */
    ~random_device()
    {
        if (m_file != RE_STD_NULLPTR)
        {
            std::fclose(m_file);
        }
    }

    /**
     * @brief Draws a number.
     *
     * @return the number.
     * @throws re_std::runtime_error if the source has failed.
     */
    result_type
    operator()()
    {
        result_type value = 0u;

#if ( defined(_WIN32) &&                                                       \
      !defined(__CYGWIN__) )
        if (::rand_s(&value) != 0)
#else
        if (std::fread(&value, sizeof(value), 1u, m_file) != 1u)
#endif
        {
            fail("random_device: the source could not be read");
        }

        return value;
    }

    /**
     * @brief Estimates how much of a number cannot be foretold.
     *
     * @return the bits: all the type has, since the system's source is a cipher
     *         kept fed.
     */
    RE_STD_NODISCARD
    double
    entropy() const RE_STD_NOEXCEPT
    {
        return static_cast<double>(numeric_limits<result_type>::digits);
    }

private:
    // not copied, as the standard has it
    RE_STD_DELETED_FN(random_device(const random_device&))
    RE_STD_DELETED_FN(random_device& operator=(const random_device&))

    // the device's file; null where the source is not one
    std::FILE* m_file;

    /**
     * @brief Opens a source.
     *
     * @param[in] _token  its name.
     */
    void
    open(
        string_view _token
    )
    {
        // rand_s has nothing to open, and no use for a name
        static_cast<void>(_token);

        // MSVC's branch is its own so that check_crt_calls.py can see that MSVC
        // never reads the calls below
#if defined(_MSC_VER)
        return;
#elif ( !defined(_WIN32) ||                                                    \
        defined(__CYGWIN__) )
        if (_token == "/dev/random")
        {
            m_file = std::fopen("/dev/random", "rb");
        }
        else if ( (_token == "/dev/urandom") ||
                  (_token == "default") )
        {
            m_file = std::fopen("/dev/urandom", "rb");
        }

        if (m_file == RE_STD_NULLPTR)
        {
            fail("random_device: no such source");
        }

        // no more is taken from the system than is asked for
        std::setvbuf(m_file, RE_STD_NULLPTR, _IONBF, 0u);
#endif

        return;
    }

    /**
     * @brief Reports what went wrong.
     *
     * @param[in] _what  what did.
     */
    static
    void
    fail(
        const char* _what
    )
    {
#if RE_STD_HAS_EXCEPTIONS
        throw re_std::runtime_error(_what);
#else
        static_cast<void>(_what);
        std::abort();
#endif
    }
};

}  // re_std

#endif  // RE_STD_HAS_RANDOM_DEVICE


#endif  // RE_STD_RANDOM_DEVICE_HPP
