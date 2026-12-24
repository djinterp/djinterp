/*******************************************************************************
* djinterp [re_std]                                                  complex.hpp
*
* The class template complex:
*   A real and an imaginary part of one number type, with the assignments and
* the compound operators. It is re_std's own class at every level, so
* std::complex is a different type.
*
*   THE PARTS ARE AN ARRAY OF TWO, as std promises: a complex<Type>* may be read
* as a Type* of twice the length, which is what FFT and BLAS libraries take, and
* has the layout of C's _Complex and of std::complex.
*
*   THREE THINGS CAME LATER IN std AND ARE HERE AT EVERY LEVEL: real(value) and
* imag(value), C++11's; constexpr on what changes a number, C++20's, here from
* C++14; and one class template with one converting constructor, C++23's,
* explicit where a part could lose precision, in place of the three
* specializations before it.
*
*   A Type OTHER THAN float, double AND long double IS UNSPECIFIED BY std. Here
* the class and its arithmetic work for one with the usual operators, by the
* textbook formulas, and so for a complex<int>.
*
* HOW TO USE
* ----------
*   Include this header for re_std::complex<Type> itself; the other operators
* are in arithmetic.hpp and comparison.hpp, part of re_std's <complex>.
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
* path:      /inc/re_std/cpp/complex/complex.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHICH CONVERSIONS ARE IMPLICIT
    ------------------------------
2.  COMPLEX
    -------
*/

#ifndef RE_STD_COMPLEX_HPP
#define RE_STD_COMPLEX_HPP 1

// re_std
#include "../../config.hpp"              // RE_STD_* configuration
#include "./complex_internal.hpp"        // complex_arithmetic
#include "../type_traits/enable_if.hpp"  // enable_if


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  WHICH CONVERSIONS ARE IMPLICIT
//==============================================================================

    // complex_converts
    //   struct: only named, by the pointer that stands in for a constraint.
    struct complex_converts;

    // complex_rank
    //   trait: how wide a floating-point type is; 0 for any other type.
    template<typename Type>
    struct complex_rank
    {
        // value
        //   constant: 0: unranked.
        static const int value = 0;
    };

    // complex_rank<float>
    //   trait: float's rank.
    template<>
    struct complex_rank<float>
    {
        // value
        //   constant: 1.
        static const int value = 1;
    };

    // complex_rank<double>
    //   trait: double's rank.
    template<>
    struct complex_rank<double>
    {
        // value
        //   constant: 2.
        static const int value = 2;
    };

    // complex_rank<long double>
    //   trait: long double's rank.
    template<>
    struct complex_rank<long double>
    {
        // value
        //   constant: 3.
        static const int value = 3;
    };

    // complex_widens
    //   trait: true if a complex<From> converts to a complex<To> without the
    // program's saying so: To ranks no lower, or one of them has no rank.
    template<typename From,
             typename To>
    struct complex_widens
    {
        // value
        //   constant: whether the conversion is implicit.
        static const bool value =
            ( (complex_rank<From>::value == 0)  ||
              (complex_rank<To>::value == 0)    ||
              (complex_rank<From>::value <= complex_rank<To>::value) );
    };

    // complex_access
    //   struct: the parts themselves, which get<Index> gives references to.
    struct complex_access;

}  // internal


//==============================================================================
// 2.  COMPLEX
//==============================================================================

// complex
//   class: a complex number, its parts of type Type.
template<typename Type>
class complex
{
    friend struct internal::complex_access;

    Type m_part[2];

public:
    // value_type
    //   type: the type of a part.
    typedef Type value_type;

    /**
     * @brief Makes a number of its parts.
     *
     * @note    With no argument it is 0, and a real number converts implicitly.
     *
     * @param[in] _real  the real part.
     * @param[in] _imag  the imaginary part.
     */
    RE_STD_CONSTEXPR
    complex(
        const Type& _real = Type(),
        const Type& _imag = Type()
    )
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
        : m_part{ _real, _imag }
    {}
#else
    {
        m_part[0] = _real;
        m_part[1] = _imag;
    }
#endif

    /**
     * @brief Converts from a narrower complex type, or one std ranks no
     *        differently.
     *
     * @param[in] _other  the number to convert.
     */
    template<typename Other>
    RE_STD_CONSTEXPR
    complex(
        const complex<Other>& _other,
        typename enable_if<
            internal::complex_widens<Other, Type>::value,
            internal::complex_converts>::type* = 0
    )
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
        : m_part{ static_cast<Type>(_other.real()),
                  static_cast<Type>(_other.imag()) }
    {}
#else
    {
        m_part[0] = static_cast<Type>(_other.real());
        m_part[1] = static_cast<Type>(_other.imag());
    }
#endif

    /**
     * @brief Converts from a wider complex type, each part rounded.
     *
     * @note    explicit, since it may lose precision.
     *
     * @param[in] _other  the number to convert.
     */
    template<typename Other>
    RE_STD_CONSTEXPR explicit
    complex(
        const complex<Other>& _other,
        typename enable_if<
            !internal::complex_widens<Other, Type>::value,
            internal::complex_converts>::type* = 0
    )
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
        : m_part{ static_cast<Type>(_other.real()),
                  static_cast<Type>(_other.imag()) }
    {}
#else
    {
        m_part[0] = static_cast<Type>(_other.real());
        m_part[1] = static_cast<Type>(_other.imag());
    }
#endif

    /**
     * @brief Returns the real part.
     *
     * @return the real part.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR
    Type
    real() const
    {
        return m_part[0];
    }

    /**
     * @brief Returns the imaginary part.
     *
     * @return the imaginary part.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR
    Type
    imag() const
    {
        return m_part[1];
    }

    /**
     * @brief Sets the real part.
     *
     * @param[in] _value  the new real part.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    real(
        Type _value
    )
    {
        m_part[0] = _value;
    }

    /**
     * @brief Sets the imaginary part.
     *
     * @param[in] _value  the new imaginary part.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    imag(
        Type _value
    )
    {
        m_part[1] = _value;
    }

    /**
     * @brief Assigns a real number, the imaginary part 0.
     *
     * @param[in] _value  the real number.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    complex&
    operator=(
        const Type& _value
    )
    {
        m_part[0] = _value;
        m_part[1] = Type();

        return *this;
    }

    /**
     * @brief Adds a real number, to the real part alone.
     *
     * @param[in] _value  the real number.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    complex&
    operator+=(
        const Type& _value
    )
    {
        m_part[0] += _value;

        return *this;
    }

    /**
     * @brief Subtracts a real number, from the real part alone.
     *
     * @param[in] _value  the real number.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    complex&
    operator-=(
        const Type& _value
    )
    {
        m_part[0] -= _value;

        return *this;
    }

    /**
     * @brief Multiplies both parts by a real number.
     *
     * @param[in] _value  the real number.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    complex&
    operator*=(
        const Type& _value
    )
    {
        // a copy, as _value may be one of the parts
        const Type value = _value;

        m_part[0] *= value;
        m_part[1] *= value;

        return *this;
    }

    /**
     * @brief Divides both parts by a real number.
     *
     * @param[in] _value  the real number.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    complex&
    operator/=(
        const Type& _value
    )
    {
        // a copy, as _value may be one of the parts
        const Type value = _value;

        m_part[0] /= value;
        m_part[1] /= value;

        return *this;
    }

    /**
     * @brief Assigns a number of another complex type, each part converted.
     *
     * @param[in] _other  the number to assign.
     * @return *this.
     */
    template<typename Other>
    RE_STD_CONSTEXPR_CPP14
    complex&
    operator=(
        const complex<Other>& _other
    )
    {
        m_part[0] = static_cast<Type>(_other.real());
        m_part[1] = static_cast<Type>(_other.imag());

        return *this;
    }

    /**
     * @brief Adds a complex number, part by part.
     *
     * @param[in] _other  the other operand.
     * @return *this.
     */
    template<typename Other>
    RE_STD_CONSTEXPR_CPP14
    complex&
    operator+=(
        const complex<Other>& _other
    )
    {
        m_part[0] += static_cast<Type>(_other.real());
        m_part[1] += static_cast<Type>(_other.imag());

        return *this;
    }

    /**
     * @brief Subtracts a complex number, part by part.
     *
     * @param[in] _other  the other operand.
     * @return *this.
     */
    template<typename Other>
    RE_STD_CONSTEXPR_CPP14
    complex&
    operator-=(
        const complex<Other>& _other
    )
    {
        m_part[0] -= static_cast<Type>(_other.real());
        m_part[1] -= static_cast<Type>(_other.imag());

        return *this;
    }

    /**
     * @brief Multiplies by a complex number.
     *
     * @param[in] _other  the other operand.
     * @return *this, infinite where an operand is and neither is 0.
     */
    template<typename Other>
    RE_STD_CONSTEXPR_CPP14
    complex&
    operator*=(
        const complex<Other>& _other
    )
    {
        const internal::complex_kernel::complex_parts<Type> result =
            internal::complex_arithmetic<Type>::multiply(
                internal::complex_kernel::make<Type>(m_part[0], m_part[1]),
                internal::complex_kernel::make<Type>(
                    static_cast<Type>(_other.real()),
                    static_cast<Type>(_other.imag())));

        m_part[0] = result.part[0];
        m_part[1] = result.part[1];

        return *this;
    }

    /**
     * @brief Divides by a complex number.
     *
     * @param[in] _other  the other operand.
     * @return *this: infinite where it alone was, or _other alone is 0.
     */
    template<typename Other>
    RE_STD_CONSTEXPR_CPP14
    complex&
    operator/=(
        const complex<Other>& _other
    )
    {
        const internal::complex_kernel::complex_parts<Type> result =
            internal::complex_arithmetic<Type>::divide(
                internal::complex_kernel::make<Type>(m_part[0], m_part[1]),
                internal::complex_kernel::make<Type>(
                    static_cast<Type>(_other.real()),
                    static_cast<Type>(_other.imag())));

        m_part[0] = result.part[0];
        m_part[1] = result.part[1];

        return *this;
    }
};

}  // re_std


#endif  // RE_STD_COMPLEX_HPP
