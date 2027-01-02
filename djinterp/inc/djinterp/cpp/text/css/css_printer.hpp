/*******************************************************************************
* djinterp [text]                                                css_printer.hpp
*
* Sink-based output for CSS stylesheets - the CSS analogue of pdf_printer /
* DDocumentPrinter.
*   A DCssPrinter<Sink> routes a stylesheet's rendered CSS to any sink (a
* callable taking `(const char*, std::size_t)`), so stylesheet output flows
* through the same sink abstraction as the rest of the framework. The stylesheet
* owns the render_to_css / render_to_minified_css / render_to_scss methods; this
* header only forwards their bytes.
*
*   The DCssRenderMode selector chooses which render method a printer invokes
* (pretty / minified / scss), so the same sink path serves all three output
* flavours.
*
* HOW TO USE
* ----------
*   Build a stylesheet, then hand it to the helper for its destination:
*
*     css::DCssStylesheet<css::DCssDefaultBackend> sheet;
*     // ... build rules ...
*     std::string out = css::css_to_string(sheet);              // pretty
*     std::string min = css::css_to_string(sheet,
*                           css::DCssRenderMode::minified);      // minified
*     css::save_css_to_file("site.css", sheet);                  // to disk
*     css::css_to_stream(std::cout, sheet);                      // to a stream
*
* OPTIONS
* -------
*   The DCssRenderMode (pretty, minified, scss), given to each helper or
* printer, and set_mode on a printer.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/text/css/css_printer.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.24
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  RENDER MODE
    -----------
2.  THE PRINTER (DCssPrinter<Sink>)
    -------------------------------
3.  STRING / STREAM HELPERS
    -----------------------
4.  FILE PRINTER
    ------------
*/

#ifndef DJINTERP_TEXT_CSS_PRINTER_HPP
#define DJINTERP_TEXT_CSS_PRINTER_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// djinterp
#include "../../djinterp.hpp"  // framework root
#include "./css.hpp"           // DCssString, has_render_to_css_method, ...
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t

#if D_ENV_LANG_IS_CPP14_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <fstream>  // std::ofstream
#include <ios>      // std::ios
#include <ostream>  // std::ostream
#include <string>   // std::string
#include <utility>  // std::move


NS_DJINTERP

NS_CSS


//==============================================================================
// 1.  RENDER MODE
//==============================================================================

// DCssRenderMode
//   enum: selects which stylesheet render method a printer invokes.
enum class DCssRenderMode : re_std::uint8_t
{
    pretty,     // render_to_css           (formatted)
    minified,   // render_to_minified_css  (whitespace-stripped)
    scss        // render_to_scss          (SCSS-flavoured)
};

namespace internal
{

/**
 * @brief Renders a stylesheet in a mode, through the render method the mode
 *        names, which the stylesheet must have; the default backend has all
 *        three.
 *
 * @tparam    Sheet   the stylesheet's type.
 * @param[in] _sheet  the stylesheet.
 * @param[in] _mode   pretty, minified or scss.
 * @return the text.
 */
template<typename Sheet>
inline
DCssString
css_render(
    const Sheet&   _sheet,
    DCssRenderMode _mode
)
{
    switch (_mode)
    {
        case DCssRenderMode::minified:  return _sheet.render_to_minified_css();
        case DCssRenderMode::scss:      return _sheet.render_to_scss();
        case DCssRenderMode::pretty:
        default:                        return _sheet.render_to_css();
    }
}

}   // namespace internal


//==============================================================================
// 2.  THE PRINTER (DCssPrinter<Sink>)
//==============================================================================

// DCssPrinter
//   class: writes a stylesheet's rendered CSS to a sink.  Sink is
// any callable invocable as `sink(const char*, std::size_t)` (the
// same sink shape used across the framework's writers).
template<typename Sink>
class DCssPrinter
{
public:
    /**
     * @brief Constructs a printer around a sink and a mode.
     *
     * @param[in] _sink  the sink.
     * @param[in] _mode  the mode.
     */
    explicit
    DCssPrinter(
        Sink           _sink,
        DCssRenderMode _mode = DCssRenderMode::pretty
    )
        : m_sink(std::move(_sink)),
          m_mode(_mode)
    {}

    /**
     * @brief Renders a stylesheet and pushes its bytes to the sink.
     *
     * @tparam    Sheet   the stylesheet's type.
     * @param[in] _sheet  the stylesheet.
     */
    template<typename Sheet>
    void print(
        const Sheet& _sheet
    )
    {
        D_STATIC_ASSERT(
            has_render_to_css_method<clean_t<Sheet>>::value,
            "DCssPrinter::print requires a stylesheet exposing "
            "render_to_css().");

        const DCssString out = internal::css_render(_sheet,
                                                    m_mode);
        m_sink(out.data(),
               out.size());

        return;
    }

    /**
     * @brief Gives the printer's mode.
     *
     * @return the mode.
     */
    DCssRenderMode mode() const
    {
        return m_mode;
    }

    /**
     * @brief Sets the printer's mode.
     *
     * @param[in] _m  the mode.
     */
    void set_mode(
        DCssRenderMode _m
    )
    {
        m_mode = _m;

        return;
    }

private:
    Sink            m_sink;
    DCssRenderMode  m_mode;
};

/**
 * @brief Makes a printer, its sink's type deduced.
 *
 * @tparam    Sink   the sink's type.
 * @param[in] _sink  the sink.
 * @param[in] _mode  the mode.
 * @return the printer.
 */
template<typename Sink>
inline
DCssPrinter<Sink>
make_css_printer(
    Sink           _sink,
    DCssRenderMode _mode = DCssRenderMode::pretty
)
{
    return DCssPrinter<Sink>(std::move(_sink),
                             _mode);
}


//==============================================================================
// 3.  STRING / STREAM HELPERS
//==============================================================================

/**
 * @brief Renders a stylesheet to a string, in a mode.
 *
 * @tparam    Sheet   the stylesheet's type.
 * @param[in] _sheet  the stylesheet.
 * @param[in] _mode   the mode.
 * @return the CSS.
 */
template<typename Sheet>
D_NODISCARD inline
DCssString
css_to_string(
    const Sheet&   _sheet,
    DCssRenderMode _mode = DCssRenderMode::pretty
)
{
    D_STATIC_ASSERT(
        has_render_to_css_method<clean_t<Sheet>>::value,
        "css_to_string requires a stylesheet exposing render_to_css().");

    return internal::css_render(_sheet,
                                _mode);
}

/**
 * @brief Writes a stylesheet, rendered in a mode, to a stream.
 *
 * @tparam        Sheet   the stylesheet's type.
 * @param[in,out] _os     the stream.
 * @param[in]     _sheet  the stylesheet.
 * @param[in]     _mode   the mode.
 */
template<typename Sheet>
inline
void
css_to_stream(
    std::ostream&  _os,
    const Sheet&   _sheet,
    DCssRenderMode _mode = DCssRenderMode::pretty
)
{
    D_STATIC_ASSERT(
        has_render_to_css_method<clean_t<Sheet>>::value,
        "css_to_stream requires a stylesheet exposing render_to_css().");

    const DCssString out = internal::css_render(_sheet,
                                                _mode);
    _os.write(out.data(),
              static_cast<std::streamsize>(out.size()));

    return;
}


//==============================================================================
// 4.  FILE PRINTER
//==============================================================================

// DCssFilePrinter
//   class: a sink that writes rendered CSS to a file.  Usable both as
// a standalone printer (`print(sheet)`) and as a raw byte sink
// (`operator()`), mirroring pdf_file_printer.
class DCssFilePrinter
{
public:
    /**
     * @brief Constructs a printer that writes to a file, opened here in binary
     *        mode.
     *
     * @param[in] _path  the file's path.
     * @param[in] _mode  the mode.
     */
    explicit
    DCssFilePrinter(
        const std::string& _path,
        DCssRenderMode     _mode = DCssRenderMode::pretty
    )
        : m_file(_path.c_str(),
                 std::ios::out | std::ios::binary),
          m_mode(_mode)
    {}

    /**
     * @brief Writes raw bytes to the file: the sink's face.
     *
     * @param[in] _data  the bytes.
     * @param[in] _size  how many.
     */
    void operator()(
        const char* _data,
        std::size_t _size
    )
    {
        m_file.write(_data,
                     static_cast<std::streamsize>(_size));

        return;
    }

    /**
     * @brief Renders a stylesheet into the file.
     *
     * @tparam    Sheet   the stylesheet's type.
     * @param[in] _sheet  the stylesheet.
     */
    template<typename Sheet>
    void print(
        const Sheet& _sheet
    )
    {
        D_STATIC_ASSERT(
            has_render_to_css_method<clean_t<Sheet>>::value,
            "DCssFilePrinter::print requires render_to_css().");

        const DCssString out = internal::css_render(_sheet,
                                                    m_mode);
        m_file.write(out.data(),
                     static_cast<std::streamsize>(out.size()));

        return;
    }

    /**
     * @brief Tells whether the file is still good.
     *
     * @return true if it is.
     */
    D_NODISCARD
    bool good() const
    {
        return m_file.good();
    }

private:
    std::ofstream   m_file;
    DCssRenderMode  m_mode;
};

/**
 * @brief Renders a stylesheet and writes it to a file.
 *
 * @tparam    Sheet   the stylesheet's type.
 * @param[in] _path   the file's path.
 * @param[in] _sheet  the stylesheet.
 * @param[in] _mode   the mode.
 * @return true if the file stream stayed good.
 */
template<typename Sheet>
inline
bool
save_css_to_file(
    const std::string& _path,
    const Sheet&       _sheet,
    DCssRenderMode     _mode = DCssRenderMode::pretty
)
{
    DCssFilePrinter p(_path,
                      _mode);

    p.print(_sheet);

    return p.good();
}

NS_END  // css
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP14_OR_HIGHER

#endif  // floor, for now


#endif  // DJINTERP_TEXT_CSS_PRINTER_HPP
