/*******************************************************************************
* djinterp [render]                                                      obj.hpp
*
* A scene as a Wavefront OBJ file, which nearly every modelling program reads,
* and the material file that goes with it.
*   The format has places, normals, texture coordinates and faces, and for a
* material a colour and a texture. It has no joints, so a drawable goes in as it
* stands, posed; no outlines, so these stay out; and no colour of a vertex, so a
* tint goes into the materials: a tinted drawable's faces are sorted by their
* mean tint, in steps, and each step in use is a material of its own, with a
* texture of its own where the surface has one.
*   Numbers are written here digit by digit and not by printf, so a file comes
* out the same on every machine and in every locale.
*
* HOW TO USE
* ----------
*   Include render.hpp, or this header alone. Name each drawable with a DObjPart
* and call to_obj. Write m_obj to a file, m_mtl to one the options call
* m_library, and for each of m_maps a picture: the texture of the drawable it
* names, tinted (image.hpp) by its m_tint.
*
* OPTIONS
* -------
*   DObjOptions (obj_options.hpp): a comment for the first line, the material
* file's name, and into how many steps a tint is cut.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 it is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/obj.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FILES
    -----
    1.  Names
         1.  DObjPart
    2.  What is written
         1.  DObjMap
         2.  DObjFiles
2.  WRITING
    -------
    1.  Numbers
         1.  fixed_text
    2.  Scenes
         1.  to_obj
*/

#ifndef DJINTERP_RENDER_OBJ_HPP
#define DJINTERP_RENDER_OBJ_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (README
// rule 5); its module's floor is C++11, but math/geometry/geometry_common.hpp,
// which it reaches, needs C++17. The owner's ruling: compile at every level
// first; port down only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <array>             // std::array
#include <cmath>             // std::fabs, std::floor
#include <cstddef>           // std::size_t
#include <initializer_list>  // std::initializer_list
#include <map>               // std::map
#include <set>               // std::set
#include <string>            // std::string, std::to_string
#include <vector>            // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp"                 // framework root
#include "../../math/cpp/linear_algebra/vector.hpp"  // vector, norm
#include "./drawable.hpp"                            // DDrawable, vertex_of
#include "./image.hpp"                               // encode_channel
#include "./obj_options.hpp"                         // DObjOptions
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint64_t


NS_DJINTERP
namespace render3d
{


//==============================================================================
// 1.  FILES
//==============================================================================

// 1.1    Names
//------------------------------------------------------------------------------
// 1.1.1
// DObjPart
//   struct: what an OBJ file calls a drawable: its object, its material, and
// the file of its texture, empty for none. Drawables in a row with one m_object
// are one object of the file. Those with one m_material share it, and it is the
// first one's surface. A name has no space in it.
struct DObjPart
{
    std::string m_object;
    std::string m_material;
    std::string m_map;
};

// 1.2    What is written
//------------------------------------------------------------------------------
// 1.2.1
// DObjMap
//   struct: a texture a material asks for: its file, the number of the drawable
// whose texture it is made from, and the linear colour that is multiplied by,
// all ones for the texture as it is.
template<typename Type = double>
struct DObjMap
{
    std::string                   m_file;
    std::size_t                   m_drawable = 0;
    math::linalg::vector<Type, 3> m_tint;
};

// 1.2.2
// DObjFiles
//   struct: a scene in its files: the text of the OBJ file, that of the
// material file, and the textures, each once.
template<typename Type = double>
struct DObjFiles
{
    std::string                 m_obj;
    std::string                 m_mtl;
    std::vector<DObjMap<Type> > m_maps;
};


//==============================================================================
// 2.  WRITING
//==============================================================================

// 2.1    Numbers
//------------------------------------------------------------------------------
// 2.1.1
// fixed_text
/**
 * @brief A number as text, with a set count of digits after its point.
 *
 * @param[in] _value   the number. A half is rounded away from 0; what is no
 *                     number is written as 0, and one past 2^53 of its last
 *                     digit as just short of that.
 * @param[in] _digits  how many digits follow the point; no point for 0.
 * @return the text, with a - before a number below 0, though it round to 0.
 */
D_NODISCARD inline
std::string
fixed_text(
    double      _value,
    std::size_t _digits
)
{
    // up to here a double tells every whole number apart
    const double most  = 9007199254740991.0;
    double       scale = 1.0;

    for (std::size_t i = 0; i < _digits; ++i)
    {
        scale *= 10.0;
    }

    // how many of its last digit it has; the first test is false for no number
    const double units = std::floor(std::fabs(_value) * scale + 0.5);
    const double count = (units >= 0.0) ? ((units < most) ? units : most)
                                        : 0.0;
    std::string  text  = std::to_string(static_cast<re_std::uint64_t>(count));

    // a digit stands before the point
    if (text.size() <= _digits)
    {
        text.insert(0u,
                    _digits + 1u - text.size(),
                    '0');
    }

    if (_digits != 0u)
    {
        text.insert(text.size() - _digits,
                    1u,
                    '.');
    }

    if (_value < 0.0)
    {
        text.insert(0u,
                    1u,
                    '-');
    }

    return text;
}

// 2.2    Scenes
//------------------------------------------------------------------------------
NS_INTERNAL

    // DObjFaces
    //   struct: the faces of a drawable that have one step of tint, and the
    // mean tint of the first of them.
    template<typename Type>
    struct DObjFaces
    {
        math::linalg::vector<Type, 3> m_tint;
        std::vector<std::size_t>      m_faces;
    };

    // DObjWriter
    //   struct: the files so far, what they hold already, and the numbers that
    // the next vertex and the next texture coordinate get.
    template<typename Type>
    struct DObjWriter
    {
        std::size_t           m_steps  = 0;
        DObjFiles<Type>       m_files;
        std::set<std::string> m_materials;
        std::set<std::string> m_names;
        std::size_t           m_vertex = 1;
        std::size_t           m_uv     = 1;
    };

    // obj_line
    //   function: adds a line of numbers to a text, after a word.
    inline
    void
    obj_line(
        std::string&                  _text,
        const char*                   _word,
        std::initializer_list<double> _values,
        std::size_t                   _digits
    )
    {
        _text += _word;

        for (const double each : _values)
        {
            _text += ' ';
            _text += fixed_text(each,
                                _digits);
        }

        _text += '\n';

        return;
    }

    // obj_vertices
    //   function: adds a drawable's vertices to a text.
    template<typename Type>
    void
    obj_vertices(
        std::string&           _text,
        const DDrawable<Type>& _mesh
    )
    {
        for (std::size_t i = 0; i < _mesh.vertex_count(); ++i)
        {
            const auto   place  = vertex_of<double>(_mesh.m_positions,
                                                    i);
            const auto   normal = vertex_of<double>(_mesh.m_normals,
                                                    i);
            const double size   = norm(normal);
            const double length = (size > 0.0) ? size : 1.0;

            obj_line(_text,
                     "v",
                     { place[0], place[1], place[2] },
                     7u);
            obj_line(_text,
                     "vn",
                     { normal[0] / length,
                       normal[1] / length,
                       normal[2] / length },
                     6u);
        }

        // the format counts v from the bottom
        for (std::size_t i = 0; i + 1u < _mesh.m_uvs.size(); i += 2u)
        {
            obj_line(_text,
                     "vt",
                     { static_cast<double>(_mesh.m_uvs[i]),
                       1.0 - static_cast<double>(_mesh.m_uvs[i + 1u]) },
                     7u);
        }

        return;
    }

    // obj_tint
    //   function: the mean tint of a face's corners; white without tints.
    template<typename Type>
    D_NODISCARD
    math::linalg::vector<Type, 3>
    obj_tint(
        const DDrawable<Type>& _mesh,
        std::size_t            _face
    )
    {
        const Type                    one = static_cast<Type>(1);
        math::linalg::vector<Type, 3> result(one,
                                             one,
                                             one);

        // none of the vertices has a colour
        if (_mesh.m_tints.empty())
        {
            return result;
        }

        for (std::size_t i = 0; i < 3; ++i)
        {
            Type sum = static_cast<Type>(0);

            for (std::size_t j = 0; j < 3; ++j)
            {
                const std::size_t vertex = _mesh.m_indices[_face * 3u + j];

                sum += static_cast<Type>(_mesh.m_tints[vertex * 4u + i]) /
                       static_cast<Type>(255);
            }

            const Type mean = sum / static_cast<Type>(3);

            result[i] = (mean < one) ? mean : one;
        }

        return result;
    }

    // obj_sorted
    //   function: a drawable's faces by the step their tint falls into, in the
    // order the steps first come up.
    template<typename Type>
    D_NODISCARD
    std::vector<DObjFaces<Type> >
    obj_sorted(
        const DDrawable<Type>& _mesh,
        std::size_t            _steps
    )
    {
        std::map<std::array<std::size_t, 3>, std::size_t> known;
        std::vector<DObjFaces<Type> >                     result;

        for (std::size_t i = 0; i < _mesh.triangle_count(); ++i)
        {
            const auto                 tint = obj_tint(_mesh,
                                                       i);
            std::array<std::size_t, 3> step{};

            for (std::size_t j = 0; j < 3; ++j)
            {
                step[j] = static_cast<std::size_t>(
                    tint[j] * static_cast<Type>(_steps) +
                    static_cast<Type>(0.5));
            }

            const auto found = known.emplace(step,
                                             result.size());

            // the first of its step
            if (found.second)
            {
                result.push_back({ tint, {} });
            }

            result[found.first->second].m_faces.push_back(i);
        }

        return result;
    }

    // obj_suffix
    //   function: what a tint adds to a name: its three steps; nothing for
    // white, which changes nothing.
    template<typename Type>
    D_NODISCARD
    std::string
    obj_suffix(
        const math::linalg::vector<Type, 3>& _tint,
        std::size_t                          _steps
    )
    {
        const Type  one   = static_cast<Type>(1);
        const Type  steps = static_cast<Type>(_steps);
        std::string result;

        if ( (_tint[0] >= one)  &&
             (_tint[1] >= one)  &&
             (_tint[2] >= one) )
        {
            return result;
        }

        for (std::size_t i = 0; i < 3; ++i)
        {
            result += '_';
            result += std::to_string(static_cast<std::size_t>(
                _tint[i] * steps + static_cast<Type>(0.5)));
        }

        return result;
    }

    // obj_map
    //   function: the file of a tinted texture, which is put on the list of
    // textures unless it is there.
    template<typename Type>
    D_NODISCARD
    std::string
    obj_map(
        DObjWriter<Type>&                    _writer,
        const std::string&                   _file,
        std::size_t                          _drawable,
        const math::linalg::vector<Type, 3>& _tint,
        const std::string&                   _suffix
    )
    {
        const std::size_t point  = _file.rfind('.');
        std::string       result = _file;

        // before the ending, where the name has one
        result.insert((point == std::string::npos) ? _file.size() : point,
                      _suffix);

        if (_writer.m_names.insert(result).second)
        {
            _writer.m_files.m_maps.push_back({ result, _drawable, _tint });
        }

        return result;
    }

    // obj_material
    //   function: the name of a drawable's material in one tint, which is
    // written into the material file unless it is there.
    template<typename Type>
    D_NODISCARD
    std::string
    obj_material(
        DObjWriter<Type>&                    _writer,
        const DObjPart&                      _part,
        std::size_t                          _drawable,
        const DSurface<Type>&                _surface,
        const math::linalg::vector<Type, 3>& _tint
    )
    {
        const std::string suffix = obj_suffix(_tint,
                                              _writer.m_steps);
        const std::string name   = _part.m_material + suffix;
        std::string&      text   = _writer.m_files.m_mtl;

        // it is there
        if (!_writer.m_materials.insert(name).second)
        {
            return name;
        }

        text += "newmtl " + name + '\n';
        obj_line(text,
                 "Kd",
                 { static_cast<double>(
                       encode_channel(_surface.m_color[0] * _tint[0])),
                   static_cast<double>(
                       encode_channel(_surface.m_color[1] * _tint[1])),
                   static_cast<double>(
                       encode_channel(_surface.m_color[2] * _tint[2])) },
                 6u);
        text += "illum 1\n";

        // something shows through it
        if (_surface.m_opacity < static_cast<Type>(1))
        {
            obj_line(text,
                     "d",
                     { static_cast<double>(_surface.m_opacity) },
                     6u);
        }

        if (!_part.m_map.empty())
        {
            text += "map_Kd " + obj_map(_writer,
                                        _part.m_map,
                                        _drawable,
                                        _tint,
                                        suffix) + '\n';
        }

        text += '\n';

        return name;
    }

    // obj_corner
    //   function: a corner of a face as the format writes it: the numbers of
    // its place, its texture coordinate and its normal.
    template<typename Type>
    D_NODISCARD
    std::string
    obj_corner(
        const DObjWriter<Type>& _writer,
        const DDrawable<Type>&  _mesh,
        std::size_t             _corner
    )
    {
        const std::size_t vertex = _mesh.m_indices[_corner];
        const std::string place  = std::to_string(_writer.m_vertex + vertex);
        const std::string uv     = _mesh.m_uvs.empty()
                                       ? std::string()
                                       : std::to_string(_writer.m_uv + vertex);

        return place + '/' + uv + '/' + place;
    }

    // obj_default_part
    //   function: a name for a drawable that has been given none.
    template<typename Type>
    D_NODISCARD
    DObjPart
    obj_default_part(
        const DDrawable<Type>& _mesh,
        std::size_t            _drawable
    )
    {
        const std::string number = std::to_string(_drawable);
        const bool        has    = (_mesh.m_surface.m_map != nullptr);

        return { "object_" + number,
                 "material_" + number,
                 has ? ("map_" + number + ".png") : std::string() };
    }

NS_END  // internal

// 2.2.1
// to_obj
/**
 * @brief Writes a scene as an OBJ file, its material file and its textures.
 *
 * @param[in] _scene    the drawables, posed as they are to stand; outlines are
 *                      left out.
 * @param[in] _parts    the names of each, in the same order. One without gets
 *                      object_N, material_N and, with a texture, map_N.png, N
 *                      its number from 0.
 * @param[in] _options  how the file is written.
 * @return the files: places and texture coordinates to seven digits, normals
 *         and colours to six.
 */
template<typename Type>
D_NODISCARD
DObjFiles<Type>
to_obj(
    const std::vector<DDrawable<Type> >& _scene,
    const std::vector<DObjPart>&         _parts   = {},
    const DObjOptions&                   _options = {}
)
{
    internal::DObjWriter<Type> writer;
    std::string&               text = writer.m_files.m_obj;
    std::string                object;

    writer.m_steps = _options.m_steps;

    if (!_options.m_note.empty())
    {
        text += "# " + _options.m_note + '\n';
    }

    text += "mtllib " + _options.m_library + '\n';

    for (std::size_t i = 0; i < _scene.size(); ++i)
    {
        const DDrawable<Type>& mesh = _scene[i];
        const DObjPart         part = (i < _parts.size())
                                          ? _parts[i]
                                          : internal::obj_default_part(mesh,
                                                                       i);

        // an outline is ink, and no part of the shape
        if (mesh.m_shell > static_cast<Type>(0))
        {
            continue;
        }

        // the first of its object
        if ( (writer.m_vertex == 1u) ||
             (part.m_object != object) )
        {
            text   += "o " + part.m_object + '\n';
            object  = part.m_object;
        }

        internal::obj_vertices(text,
                               mesh);

        for (const auto& faces : internal::obj_sorted(mesh,
                                                      writer.m_steps))
        {
            text += "usemtl " + internal::obj_material(writer,
                                                       part,
                                                       i,
                                                       mesh.m_surface,
                                                       faces.m_tint) + '\n';

            for (const std::size_t face : faces.m_faces)
            {
                text += 'f';

                for (std::size_t j = 0; j < 3; ++j)
                {
                    text += ' ' + internal::obj_corner(writer,
                                                       mesh,
                                                       face * 3u + j);
                }

                text += '\n';
            }
        }

        writer.m_vertex += mesh.vertex_count();
        writer.m_uv     += mesh.m_uvs.size() / 2u;
    }

    return writer.m_files;
}

}  // namespace render3d
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_RENDER_OBJ_HPP
