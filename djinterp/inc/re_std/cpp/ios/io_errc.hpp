/*******************************************************************************
* djinterp [re_std]                                                  io_errc.hpp
*
* io_errc, iostream_category:
*   The one error of the stream classes, io_errc::stream, with the category it
* belongs to and what makes an error_code and an error_condition of it, as
* ios_base::failure has them. error_code and error_category are the ones of
* re_std's <system_error>, which are std's; the enumeration and its category
* are re_std's own, as std's are in its <ios>, which is not included: a code of
* the one is not equal to a code of the other.
*
* HOW TO USE
* ----------
*   Include this header for re_std::io_errc and re_std::iostream_category, part
* of re_std's <ios>; it needs C++11 or later.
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
* requires:  C++11 <--> C++26
* path:      /inc/re_std/cpp/ios/io_errc.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_IOS_IO_ERRC_HPP
#define RE_STD_IOS_IO_ERRC_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <system_error>  // is_error_code_enum, which is specialized below
// re_std
#include "../system_error/error_category.hpp"   // error_category
#include "../system_error/error_code.hpp"       // error_code
#include "../system_error/error_condition.hpp"  // error_condition


namespace re_std
{

// io_errc
//   enum: the errors of the stream classes: one.
enum class io_errc
{
    stream = 1
};

namespace internal
{

    // stream_category
    //   class: the category of io_errc.
    class stream_category
        : public error_category
    {
    public:
        /**
         * @brief Names the category.
         *
         * @return "iostream".
         */
        const char*
        name() const noexcept override
        {
            return "iostream";
        }

        /**
         * @brief Says what an error of the category is.
         *
         * @param[in] _value  the error's number.
         * @return a text of it, in std's string, as the base class has it.
         */
        std::string
        message(
            int _value
        ) const override
        {
            return ( (_value == static_cast<int>(io_errc::stream))
                     ? "iostream error"
                     : "unknown iostream error" );
        }
    };

}  // internal

/**
 * @brief Gives the category that io_errc's errors are of.
 *
 * @return the one object of it.
 */
inline
const error_category&
iostream_category() noexcept
{
    static const internal::stream_category category;

    return category;
}

/**
 * @brief Makes an error_code of an io_errc.
 *
 * @param[in] _error  the error.
 * @return the code, of iostream_category().
 */
inline
error_code
make_error_code(
    io_errc _error
) noexcept
{
    return error_code(static_cast<int>(_error),
                      iostream_category());
}

/**
 * @brief Makes an error_condition of an io_errc.
 *
 * @param[in] _error  the error.
 * @return the condition, of iostream_category().
 */
inline
error_condition
make_error_condition(
    io_errc _error
) noexcept
{
    return error_condition(static_cast<int>(_error),
                           iostream_category());
}

}  // re_std

namespace std
{

// is_error_code_enum<re_std::io_errc>
//   trait: an io_errc converts to an error_code.
template<>
struct is_error_code_enum<re_std::io_errc>
    : true_type
{};

}  // std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_IOS_IO_ERRC_HPP
