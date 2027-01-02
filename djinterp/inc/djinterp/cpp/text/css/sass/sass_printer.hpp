/*******************************************************************************
* djinterp [text]                                               sass_printer.hpp
*
* Sink-based output for Sass / SCSS stylesheets - the Sass analogue of
* DCssPrinter / pdf_printer.
*   A DSassPrinter<Sink> routes a stylesheet's rendered source to any sink (a
* callable taking `(const char*, std::size_t)`), so Sass output flows through
* the same sink abstraction as the rest of the framework.
*
*   The DSassRenderMode selector chooses which render target a printer invokes:
*     - scss          -> render_to_scss_source()  (SCSS source)
*     - indented      -> render_to_sass_source()  (indented .sass source)
*     - compiled_css  -> compile_to_css(os)        (compiled CSS)
*
*   (compile_to_css exposes only the stream form, so the compiled_css mode
* buffers through an ostringstream.)
*
* HOW TO USE
* ----------
*   Build a stylesheet, then hand it to the helper for its destination:
*
* sass::DSassStylesheet<sass::DSassDefaultBackend> sheet;
* // ... build variables / rules ...
* std::string scss = sass::sass_to_string(sheet);                  // SCSS
* std::string css  = sass::sass_to_string(sheet,
*                        sass::DSassRenderMode::compiled_css);      // CSS
* sass::save_sass_to_file("site.scss", sheet);                      // to disk
* sass::sass_to_stream(std::cout, sheet);                           // to stream
*
* OPTIONS
* -------
*   The DSassRenderMode (scss, indented, compiled_css), given to each helper or
* printer.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/text/css/sass/sass_printer.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.24
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  RENDER MODE
    -----------
2.  THE PRINTER (DSassPrinter<Sink>)
    --------------------------------
3.  STRING / STREAM HELPERS
    -----------------------
4.  FILE PRINTER
    ------------
*/

#ifndef DJINTERP_TEXT_CSS_SASS_PRINTER_HPP
#define DJINTERP_TEXT_CSS_SASS_PRINTER_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// djinterp
#include "../../../djinterp.hpp"  // framework root
#include "./sass.hpp"             // DSassString,
                                  // has_render_to_scss_source_method, ...
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t

#if D_ENV_LANG_IS_CPP14_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <fstream>  // std::ofstream
#include <ios>      // std::ios
#include <ostream>  // std::ostream
#include <sstream>  // std::ostringstream
#include <string>   // std::string
#include <utility>  // std::move


NS_DJINTERP

NS_SASS


//==============================================================================
// 1.  RENDER MODE
//==============================================================================

// DSassRenderMode
//   enum: selects which stylesheet render target a printer invokes.
enum class DSassRenderMode : re_std::uint8_t
{
    scss,           // render_to_scss_source   (SCSS source)
    indented,       // render_to_sass_source   (indented .sass source)
    compiled_css    // compile_to_css          (compiled CSS)
};

namespace internal
{

/**
 * @brief Renders a stylesheet in a mode, through the method the mode names,
 *        which the stylesheet must have; the default backend has all three.
 *
 * @tparam    Sheet   the stylesheet's type.
 * @param[in] _sheet  the stylesheet.
 * @param[in] _mode   scss, indented, or compiled_css.
 * @return the text.
 */
template<typename Sheet>
inline
DSassString
sass_render(
    const Sheet&    _sheet,
    DSassRenderMode _mode
)
{
    switch (_mode)
    {
        case DSassRenderMode::indented:
            return _sheet.render_to_sass_source();

        case DSassRenderMode::compiled_css:
        {
            std::ostringstream oss;
            _sheet.compile_to_css(oss);

            return oss.str();
        }

        case DSassRenderMode::scss:
        default:
            return _sheet.render_to_scss_source();
    }
}

}   // namespace internal


//==============================================================================
// 2.  THE PRINTER (DSassPrinter<Sink>)
//==============================================================================

// DSassPrinter
//   class: writes a stylesheet's rendered source to a sink.  Sink is
// any callable invocable as `sink(const char*, std::size_t)`.
template<typename Sink>
class DSassPrinter
{
public:
    /**
     * @brief Constructs a printer around a sink and a mode.
     *
     * @param[in] _sink  the sink.
     * @param[in] _mode  the mode.
     */
    explicit
    DSassPrinter(
        Sink            _sink,
        DSassRenderMode _mode = DSassRenderMode::scss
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
            has_render_to_scss_source_method<clean_t<Sheet>>::value,
            "DSassPrinter::print requires a stylesheet exposing "
            "render_to_scss_source().");

        const DSassString out = internal::sass_render(_sheet,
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
    DSassRenderMode mode() const
    {
        return m_mode;
    }

    /**
     * @brief Sets the printer's mode.
     *
     * @param[in] _m  the mode.
     */
    void set_mode(
        DSassRenderMode _m
    )
    {
        m_mode = _m;

        return;
    }

private:
    Sink             m_sink;
    DSassRenderMode  m_mode;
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
DSassPrinter<Sink>
make_sass_printer(
    Sink            _sink,
    DSassRenderMode _mode = DSassRenderMode::scss
)
{
    return DSassPrinter<Sink>(std::move(_sink),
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
 * @return the source.
 */
template<typename Sheet>
D_NODISCARD inline
DSassString
sass_to_string(
    const Sheet&    _sheet,
    DSassRenderMode _mode = DSassRenderMode::scss
)
{
    D_STATIC_ASSERT(
        has_render_to_scss_source_method<clean_t<Sheet>>::value,
        "sass_to_string requires a stylesheet exposing "
        "render_to_scss_source().");

    return internal::sass_render(_sheet,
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
sass_to_stream(
    std::ostream&   _os,
    const Sheet&    _sheet,
    DSassRenderMode _mode = DSassRenderMode::scss
)
{
    D_STATIC_ASSERT(
        has_render_to_scss_source_method<clean_t<Sheet>>::value,
        "sass_to_stream requires a stylesheet exposing "
        "render_to_scss_source().");

    const DSassString out = internal::sass_render(_sheet,
                                                  _mode);
    _os.write(out.data(),
              static_cast<std::streamsize>(out.size()));

    return;
}


//==============================================================================
// 4.  FILE PRINTER
//==============================================================================

// DSassFilePrinter
//   class: a sink that writes rendered Sass/SCSS to a file.  Usable
// both as a standalone printer (`print(sheet)`) and as a raw byte sink
// (`operator()`), mirroring DCssFilePrinter / pdf_file_printer.
class DSassFilePrinter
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
    DSassFilePrinter(
        const std::string& _path,
        DSassRenderMode    _mode = DSassRenderMode::scss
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
            has_render_to_scss_source_method<clean_t<Sheet>>::value,
            "DSassFilePrinter::print requires render_to_scss_source().");

        const DSassString out = internal::sass_render(_sheet,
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
    std::ofstream    m_file;
    DSassRenderMode  m_mode;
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
save_sass_to_file(
    const std::string& _path,
    const Sheet&       _sheet,
    DSassRenderMode    _mode = DSassRenderMode::scss
)
{
    DSassFilePrinter p(_path,
                       _mode);

    p.print(_sheet);

    return p.good();
}

NS_END  // sass
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP14_OR_HIGHER

#endif  // floor, for now


#endif  // DJINTERP_TEXT_CSS_SASS_PRINTER_HPP
