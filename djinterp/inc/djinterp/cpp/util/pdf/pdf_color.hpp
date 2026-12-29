/*******************************************************************************
* djinterp [utility]                                               pdf_color.hpp
*
* The PDF module's colour: the device spaces a content stream paints in, and a
* device colour built from any of the framework's colour models.
*   DPdfColor keeps rgb and cmyk in their own device spaces and folds every
* other model to rgb through the conversion hub; its r, g and b are always set,
* so an rgb-only backend reads any colour. pdf_primitives.hpp includes this
* file, so its readers see every name here.
*
* HOW TO USE
* ----------
*     DPdfColor ink  = DPdfColor::black();
*     DPdfColor fill = DPdfColor::from_rgb255(245, 245, 245);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/util/pdf/pdf_color.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  COLOR
    -----
*/

#ifndef DJINTERP_UTIL_PDF_COLOR_HPP
#define DJINTERP_UTIL_PDF_COLOR_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error, as
// pdf_primitives.hpp, which includes it, is.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <type_traits>  // std::enable_if, std::is_same
// djinterp
#include "../../djinterp.hpp"  // framework root
#include "../color/color.hpp"  // native color models + color_cast
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t


NS_DJINTERP


//==============================================================================
// 1.  COLOR
//==============================================================================

// DPdfColorSpace
//   enum: the PDF device color spaces a DPdfColor may occupy.  The
// scoped enumerators do NOT collide with the rgb / cmyk color *types*.
enum class DPdfColorSpace : re_std::uint8_t
{
    gray = 0,   // DeviceGray  (1 channel,  "g" / "G")
    rgb  = 1,   // DeviceRGB   (3 channels, "rg" / "RG")
    cmyk = 2    // DeviceCMYK  (4 channels, "k" / "K")
};

// DPdfColor
//   struct: a device color for content-stream emission.  It accepts
// ANY native color model (the default is djinterp::DRgb): rgb and cmyk
// keep their own device space, while every other model folds to rgb
// through the conversion hub.  The r/g/b view is ALWAYS populated, so
// rgb-only backends and existing call sites keep working unchanged.
struct DPdfColor
{
    DPdfColorSpace space = DPdfColorSpace::rgb;
    // the rgb view, always valid, and the cmyk channels, when space is cmyk
    double          r = 0.0, g = 0.0, b = 0.0;
    double          c = 0.0, m = 0.0, y = 0.0, k = 0.0;

    D_CONSTEXPR
    DPdfColor() = default;                  // rgb black

    /**
     * @brief Constructs a DeviceRGB colour from three channels; kept for
     *        existing call sites.
     *
     * @param[in] _r  red, 0 to 1.
     * @param[in] _g  green, 0 to 1.
     * @param[in] _b  blue, 0 to 1.
     */
    D_CONSTEXPR
    DPdfColor(
        double _r,
        double _g,
        double _b
    ) D_NOEXCEPT
        : space(DPdfColorSpace::rgb),
          r(_r),
          g(_g),
          b(_b)
    {}

    /**
     * @brief Constructs a DeviceRGB colour from a native DRgb.
     *
     * @param[in] _c  the colour.
     */
    DPdfColor(
        const DRgb& _c
    )
        : space(DPdfColorSpace::rgb),
          r(_c.r),
          g(_c.g),
          b(_c.b)
    {}

    /**
     * @brief Constructs a DeviceCMYK colour from a native DCmyk, with its RGB
     *        view filled in through the conversion hub for consumers that take
     *        only RGB.
     *
     * @param[in] _c  the colour.
     */
    DPdfColor(
        const DCmyk& _c
    )
        : space(DPdfColorSpace::cmyk),
          c(_c.c),
          m(_c.m),
          y(_c.y),
          k(_c.k)
    {
        const DRgb _fallback = color_cast<DRgb>(_c);

        r = _fallback.r;
        g = _fallback.g;
        b = _fallback.b;
    }

    /**
     * @brief Constructs a DeviceRGB colour from any other native colour model,
     *        converted through the hub.
     *
     * @tparam    Model  a native colour model other than DRgb and DCmyk.
     * @param[in] _c     the colour.
     */
    template<typename Model,
             typename = typename std::enable_if<
                 ( (is_color_model<Model>::value)                &&
                   (!std::is_same<clean_t<Model>, DRgb>::value)  &&
                   (!std::is_same<clean_t<Model>, DCmyk>::value) )>::type>
    DPdfColor(
        const Model& _c
    )
    {
        const DRgb _converted = color_cast<DRgb>(_c);

        space = DPdfColorSpace::rgb;
        r     = _converted.r;
        g     = _converted.g;
        b     = _converted.b;

        return;
    }

    /**
     * @brief Makes a single-channel DeviceGray colour.
     *
     * @param[in] _v  the gray level, 0 (black) to 1 (white).
     * @return the colour; its RGB view holds the level in all three channels.
     */
    static
    DPdfColor device_gray(
        double _v
    )
    {
        DPdfColor out;

        out.space = DPdfColorSpace::gray;
        out.r     = out.g = out.b = _v;

        return out;
    }

    /**
     * @brief Makes a DeviceRGB colour from 8-bit channels.
     *
     * @param[in] _r  red, 0 to 255.
     * @param[in] _g  green, 0 to 255.
     * @param[in] _b  blue, 0 to 255.
     * @return the colour, each channel divided by 255.
     */
    static D_CONSTEXPR
    DPdfColor from_rgb255(
        int _r,
        int _g,
        int _b
    ) D_NOEXCEPT
    {
        return DPdfColor(static_cast<double>(_r) / 255.0,
                         static_cast<double>(_g) / 255.0,
                         static_cast<double>(_b) / 255.0);
    }

    /**
     * @brief Gives this colour's RGB view, which every colour space keeps.
     *
     * @return the RGB view, as a native DRgb.
     */
    DRgb as_rgb() const
    {
        return DRgb(static_cast<channel_t>(r),
                    static_cast<channel_t>(g),
                    static_cast<channel_t>(b));
    }

    // named constants (rgb device space)

    /**
     * @brief Black, in DeviceRGB.
     *
     * @return (0, 0, 0).
     */
    static D_CONSTEXPR
    DPdfColor black() D_NOEXCEPT
    {
        return DPdfColor(0.0,
                         0.0,
                         0.0);
    }

    /**
     * @brief White, in DeviceRGB.
     *
     * @return (1, 1, 1).
     */
    static D_CONSTEXPR
    DPdfColor white() D_NOEXCEPT
    {
        return DPdfColor(1.0,
                         1.0,
                         1.0);
    }

    /**
     * @brief A dark red, in DeviceRGB.
     *
     * @return (0.8, 0, 0).
     */
    static D_CONSTEXPR
    DPdfColor red() D_NOEXCEPT
    {
        return DPdfColor(0.8,
                         0.0,
                         0.0);
    }

    /**
     * @brief A dark green, in DeviceRGB.
     *
     * @return (0, 0.6, 0).
     */
    static D_CONSTEXPR
    DPdfColor green() D_NOEXCEPT
    {
        return DPdfColor(0.0,
                         0.6,
                         0.0);
    }

    /**
     * @brief A dark blue, in DeviceRGB.
     *
     * @return (0, 0, 0.8).
     */
    static D_CONSTEXPR
    DPdfColor blue() D_NOEXCEPT
    {
        return DPdfColor(0.0,
                         0.0,
                         0.8);
    }

    /**
     * @brief A mid gray, in DeviceRGB.
     *
     * @return (0.5, 0.5, 0.5).
     */
    static D_CONSTEXPR
    DPdfColor gray() D_NOEXCEPT
    {
        return DPdfColor(0.5,
                         0.5,
                         0.5);
    }
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_UTIL_PDF_COLOR_HPP
