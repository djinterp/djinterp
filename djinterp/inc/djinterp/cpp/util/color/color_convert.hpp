/*******************************************************************************
* djinterp [utility]                                           color_convert.hpp
*
* C++ conversion facade for the djinterp color module.
*   This is a thin compile-time dispatch over the single C conversion kernel
* (color_convert.h): each wrapper is sliced to its POD, the appropriate
* d_color_convert_* routine is invoked, and the POD result is re-wrapped. No
* color math is duplicated.
*
*   RGB is the conversion hub. Same-type casts are identity; XYZ and LAB use
* their direct kernel path; every other pair routes through linear RGB.
* Conversions among RGB/HSL/HSV/CMYK/YCbCr are constexpr; any path touching LAB
* (or XYZ produced from LAB) is runtime-only (transcendental math) but uses the
* identical entry points.
*
*   Public surface:
*     color_convert<To, From>::apply(from)   - explicit conversion
*     color_cast<To>(from)                   - convenience wrapper
*     is_convertible_color[_v]<From, To>     - trait
*     color_model_type / convertible_color_type (C++20 concepts)
*
* HOW TO USE
* ----------
*   Convert with color_cast, or test convertibility with the trait:
*
*     DHsv h = color_cast<DHsv>(DRgb(0.2f, 0.4f, 0.6f));
*
*     static_assert(is_convertible_color<DRgb, DCmyk>::value, "");
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/cpp/util/color/color_convert.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.20
*                                                            revised: 2026.12.14
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KERNEL DISPATCH HELPERS (internal)
    ----------------------------------
2.  CONVERSION IMPLEMENTATION (internal)
    ------------------------------------
3.  PUBLIC INTERFACE
    ----------------
4.  TRAITS
    ------
5.  CONCEPTS (C++20)
    ----------------
*/

#ifndef DJINTERP_UTIL_COLOR_CONVERT_HPP
#define DJINTERP_UTIL_COLOR_CONVERT_HPP 1

// FLOOR, FOR NOW: below C++14 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP14_OR_HIGHER

// std
#include <type_traits>  // std::integral_constant
// djinterp
#include "../../djinterp.hpp"                     // framework root
#include "../../../c/util/color/color_convert.h"  // the C conversion kernel
#include "./color_common.hpp"                     // channel_t, the model tags
#include "./color_rgb.hpp"                        // DRgb, the hub
#include "./color_cmyk.hpp"                       // DCmyk
#include "./color_hsv.hpp"                        // DHsv
#include "./color_hsl.hpp"                        // DHsl
#include "./color_ycbcr.hpp"                      // DYcbcr
#include "./color_cie_lab.hpp"                    // DCieXyz, DCieLab


NS_DJINTERP


//==============================================================================
// 1.  KERNEL DISPATCH HELPERS (internal)
//==============================================================================

NS_INTERNAL

    /**
     * @brief Converts a colour to linear RGB, the hub every conversion passes
     *        through; an RGB colour comes back as it is.
     *
     * @param[in] _c  the colour.
     * @return the colour, in RGB.
     */
    D_CONSTEXPR_INLINE
    DRgb
    to_rgb(
        const DRgb& _c
    )
    {
        return _c;
    }

    /**
     * @brief Converts a DHsl to linear RGB through the C kernel.
     *
     * @param[in] _c  the colour.
     * @return the colour, in RGB.
     */
    D_CONSTEXPR_INLINE
    DRgb
    to_rgb(
        const DHsl& _c
    )
    {
        return d_color_convert_hsl_to_rgb(_c);
    }

    /**
     * @brief Converts a DHsv to linear RGB through the C kernel.
     *
     * @param[in] _c  the colour.
     * @return the colour, in RGB.
     */
    D_CONSTEXPR_INLINE
    DRgb
    to_rgb(
        const DHsv& _c
    )
    {
        return d_color_convert_hsv_to_rgb(_c);
    }

    /**
     * @brief Converts a DCmyk to linear RGB through the C kernel.
     *
     * @param[in] _c  the colour.
     * @return the colour, in RGB.
     */
    D_CONSTEXPR_INLINE
    DRgb
    to_rgb(
        const DCmyk& _c
    )
    {
        return d_color_convert_cmyk_to_rgb(_c);
    }

    /**
     * @brief Converts a DYcbcr to linear RGB through the C kernel.
     *
     * @param[in] _c  the colour.
     * @return the colour, in RGB.
     */
    D_CONSTEXPR_INLINE
    DRgb
    to_rgb(
        const DYcbcr& _c
    )
    {
        return d_color_convert_ycbcr_to_rgb(_c);
    }

    /**
     * @brief Converts a DCieXyz to linear RGB through the C kernel.
     *
     * @param[in] _c  the colour.
     * @return the colour, in RGB.
     */
    D_CONSTEXPR_INLINE
    DRgb
    to_rgb(
        const DCieXyz& _c
    )
    {
        return d_color_convert_xyz_to_rgb(_c);
    }

    /**
     * @brief Converts a DCieLab to linear RGB through the C kernel.
     *
     * @param[in] _c  the colour.
     * @return the colour, in RGB.
     */
    D_INLINE
    DRgb
    to_rgb(
        const DCieLab& _c
    )
    {
        return d_color_convert_lab_to_rgb(_c);
    }

    // rgb_to
    //   trait: re-wraps a linear RGB into the requested target
    // model via the kernel. No primary definition; one full
    // specialization per model.
    template<typename To>
    struct rgb_to;

    template<>
    struct rgb_to<DRgb>
    {
        /**
         * @brief Converts an RGB colour to RGB: returns it as it is.
         *
         * @param[in] _c  the colour.
         * @return the colour, as a DRgb.
         */
        D_STATIC
        D_CONSTEXPR_INLINE
        DRgb apply(
            const DRgb& _c
        )
        {
            return _c;
        }
    };

    template<>
    struct rgb_to<DHsl>
    {
        /**
         * @brief Converts an RGB colour to a DHsl through the C kernel.
         *
         * @param[in] _c  the colour.
         * @return the colour, as a DHsl.
         */
        D_STATIC
        D_CONSTEXPR_INLINE
        DHsl apply(
            const DRgb& _c
        )
        {
            return d_color_convert_rgb_to_hsl(_c);
        }
    };

    template<>
    struct rgb_to<DHsv>
    {
        /**
         * @brief Converts an RGB colour to a DHsv through the C kernel.
         *
         * @param[in] _c  the colour.
         * @return the colour, as a DHsv.
         */
        D_STATIC
        D_CONSTEXPR_INLINE
        DHsv apply(
            const DRgb& _c
        )
        {
            return d_color_convert_rgb_to_hsv(_c);
        }
    };

    template<>
    struct rgb_to<DCmyk>
    {
        /**
         * @brief Converts an RGB colour to a DCmyk through the C kernel.
         *
         * @param[in] _c  the colour.
         * @return the colour, as a DCmyk.
         */
        D_STATIC
        D_CONSTEXPR_INLINE
        DCmyk apply(
            const DRgb& _c
        )
        {
            return d_color_convert_rgb_to_cmyk(_c);
        }
    };

    template<>
    struct rgb_to<DYcbcr>
    {
        /**
         * @brief Converts an RGB colour to a DYcbcr through the C kernel.
         *
         * @param[in] _c  the colour.
         * @return the colour, as a DYcbcr.
         */
        D_STATIC
        D_CONSTEXPR_INLINE
        DYcbcr apply(
            const DRgb& _c
        )
        {
            return d_color_convert_rgb_to_ycbcr(_c);
        }
    };

    template<>
    struct rgb_to<DCieXyz>
    {
        /**
         * @brief Converts an RGB colour to a DCieXyz through the C kernel.
         *
         * @param[in] _c  the colour.
         * @return the colour, as a DCieXyz.
         */
        D_STATIC
        D_CONSTEXPR_INLINE
        DCieXyz apply(
            const DRgb& _c
        )
        {
            return d_color_convert_rgb_to_xyz(_c);
        }
    };

    // rgb_to<DCieLab>
    //   trait: rgb to CIE L*a*b*.
    template<>
    struct rgb_to<DCieLab>
    {
        /**
         * @brief Converts an RGB colour to a DCieLab through the C kernel.
         *
         * @param[in] _c  the colour.
         * @return the colour, as a DCieLab.
         */
        D_STATIC
        D_INLINE
        DCieLab apply(
            const DRgb& _c
        )
        {
            return d_color_convert_rgb_to_lab(_c);
        }
    };

NS_END  // internal


//==============================================================================
// 2.  CONVERSION IMPLEMENTATION (internal)
//==============================================================================

NS_INTERNAL

    // color_convert_helper
    //   trait: primary template. Routes an arbitrary source model
    // to an arbitrary target model through the linear RGB hub.
    template<typename From,
             typename To>
    struct color_convert_helper
    {
        /**
         * @brief Converts a colour of one model to another through RGB, the
         *        hub.
         *
         * @param[in] _from  the colour.
         * @return the colour, in the target model.
         */
        D_STATIC
        D_CONSTEXPR_INLINE
        To apply(
            const From& _from
        )
        {
            return rgb_to<To>::apply(to_rgb(_from));
        }
    };

    // color_convert_helper (identity)
    //   trait: same source and target model returns the input
    // unchanged (no lossy round trip).
    template<typename Type>
    struct color_convert_helper<Type, Type>
    {
        /**
         * @brief Converts a colour to its own model: returns it as it is.
         *
         * @param[in] _from  the colour.
         * @return the colour.
         */
        D_STATIC
        D_CONSTEXPR_INLINE
        Type apply(
            const Type& _from
        )
        {
            return _from;
        }
    };

    // color_convert_helper (XYZ -> LAB)
    //   trait: direct kernel path, avoiding the RGB round trip.
    template<>
    struct color_convert_helper<DCieXyz, DCieLab>
    {
        /**
         * @brief Converts XYZ to L*a*b* directly, without passing through RGB.
         *
         * @param[in] _from  the colour.
         * @return the colour, as a DCieLab.
         */
        D_STATIC
        D_INLINE
        DCieLab apply(
            const DCieXyz& _from
        )
        {
            return d_color_convert_xyz_to_lab(_from);
        }
    };

    // color_convert_helper (LAB -> XYZ)
    //   trait: direct kernel path, avoiding the RGB round trip.
    template<>
    struct color_convert_helper<DCieLab, DCieXyz>
    {
        /**
         * @brief Converts L*a*b* to XYZ directly, without passing through RGB.
         *
         * @param[in] _from  the colour.
         * @return the colour, as a DCieXyz.
         */
        D_STATIC
        D_INLINE
        DCieXyz apply(
            const DCieLab& _from
        )
        {
            return d_color_convert_lab_to_xyz(_from);
        }
    };

NS_END  // internal


//==============================================================================
// 3.  PUBLIC INTERFACE
//==============================================================================

// color_convert
//   trait: public conversion entry point. Strips qualifiers from
// the operands and delegates to the internal implementation.
// Parameterized target-first to read as color_convert<To, From>.
template<typename To,
         typename From>
struct color_convert
{
    /**
     * @brief Converts a colour from one model to another, by the shortest route
     *        the helpers know: as it is, XYZ and L*a*b* directly, else through
     *        RGB.
     *
     * @param[in] _from  the colour.
     * @return the colour, in the target model.
     */
    D_STATIC
    D_CONSTEXPR_INLINE
    To apply(
        const From& _from
    )
    {
        return internal::color_convert_helper<clean_t<From>,
                                            clean_t<To>>::apply(_from);
    }
};

/**
 * @brief Converts a colour to another model, deducing the source model, as in
 *        auto h = color_cast<DHsl>(my_rgb).
 *
 * @tparam    To     the target model.
 * @tparam    From   the source model.
 * @param[in] _from  the colour.
 * @return the colour, in the target model.
 */
template<typename To,
         typename From>
D_CONSTEXPR_INLINE
To
color_cast(
    const From& _from
)
{
    return color_convert<To, From>::apply(_from);
}


//==============================================================================
// 4.  TRAITS
//==============================================================================

NS_INTERNAL

    // color_convert_impl
    //   trait: SFINAE detector; true when both operands are color
    // models (and therefore inter-convertible through RGB).
    template<typename From,
             typename To,
             typename = void>
    struct color_convert_impl
    {
        static D_CONSTEXPR_VAR bool value = false;
    };

    // color_convert_impl (specialization)
    //   trait: success case when both types expose model_tag.
    template<typename From,
             typename To>
    struct color_convert_impl<From,
                                To,
                                void_t<typename clean_t<From>::model_tag,
                                       typename clean_t<To>::model_tag>>
    {
        static D_CONSTEXPR_VAR bool value = true;
    };

NS_END  // internal

// is_convertible_color
//   trait: true if a conversion from From to To is supported.  An
// integral_constant, like is_color_model, so it has ::type and ::value_type,
// converts to bool, and composes with the standard library's traits.
template<typename From,
         typename To>
struct is_convertible_color
    : std::integral_constant<bool,
                             internal::color_convert_impl<From, To>::value>
{};

// is_convertible_color_v
//   constant: convenience accessor for
// is_convertible_color<From, To>::value.
template<typename From,
         typename To>
static D_CONSTEXPR_VAR bool is_convertible_color_v =
    is_convertible_color<From, To>::value;


//==============================================================================
// 5.  CONCEPTS (C++20)
//==============================================================================

#if D_ENV_LANG_IS_CPP20_OR_HIGHER

// color_model_type
//   concept: satisfied by any color model wrapper.
template<typename Type>
concept color_model_type = is_color_model_v<Type>;

// convertible_color_type
//   concept: satisfied when From converts to To.
template<typename From,
         typename To>
concept convertible_color_type = is_convertible_color_v<From, To>;

#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER

NS_END  // djinterp

#endif  // floor, for now

#endif  // DJINTERP_UTIL_COLOR_CONVERT_HPP
