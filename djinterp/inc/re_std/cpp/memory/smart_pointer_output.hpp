/*******************************************************************************
* djinterp [re_std]                                     smart_pointer_output.hpp
*
* operator<< of unique_ptr and shared_ptr:
*   Writes the address that one points at to a stream of std's, as it writes
* that of any pointer. Whoever writes includes <ostream>, which this header
* does not bring.
*
* HOW TO USE
* ----------
*   std::cout << p;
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
* path:      /inc/re_std/cpp/memory/smart_pointer_output.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_MEMORY_SMART_POINTER_OUTPUT_HPP
#define RE_STD_MEMORY_SMART_POINTER_OUTPUT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <iosfwd>  // basic_ostream
// re_std
#include "../type_traits/type_traits.hpp"  // enable_if, is_convertible
#include "../utility/declval.hpp"          // declval
#include "./shared_ptr.hpp"                // shared_ptr
#include "./unique_ptr.hpp"                // unique_ptr


namespace re_std
{

namespace internal
{

    // is_pointer_written
    //   trait: whether a stream writes a pointer of a type.
    template<typename Stream,
             typename Pointer,
             typename = void>
    struct is_pointer_written
        : false_type
    {};

    // is_pointer_written<Stream, Pointer, void_t<...>>
    //   trait: where << can be written.
    template<typename Stream,
             typename Pointer>
    struct is_pointer_written<
        Stream,
        Pointer,
        void_t<decltype(re_std::declval<Stream&>() <<
                        re_std::declval<Pointer>())> >
        : true_type
    {};

}  // internal

/**
 * @brief Writes where a unique_ptr points.
 *
 * @param[in,out] _stream   where to.
 * @param[in]     _pointer  the pointer.
 * @return the stream.
 */
template<typename CharT,
         typename Traits,
         typename Type,
         typename Deleter>
typename enable_if<
    internal::is_pointer_written<
        std::basic_ostream<CharT, Traits>,
        typename unique_ptr<Type, Deleter>::pointer>::value,
    std::basic_ostream<CharT, Traits>&>::type
operator<<(
    std::basic_ostream<CharT, Traits>& _stream,
    const unique_ptr<Type, Deleter>&   _pointer
)
{
    _stream << _pointer.get();

    return _stream;
}

/**
 * @brief Writes where a shared_ptr points.
 *
 * @param[in,out] _stream   where to.
 * @param[in]     _pointer  the pointer.
 * @return the stream.
 */
template<typename CharT,
         typename Traits,
         typename Type>
typename enable_if<
    internal::is_pointer_written<
        std::basic_ostream<CharT, Traits>,
        typename shared_ptr<Type>::element_type*>::value,
    std::basic_ostream<CharT, Traits>&>::type
operator<<(
    std::basic_ostream<CharT, Traits>& _stream,
    const shared_ptr<Type>&            _pointer
)
{
    _stream << _pointer.get();

    return _stream;
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_SMART_POINTER_OUTPUT_HPP
