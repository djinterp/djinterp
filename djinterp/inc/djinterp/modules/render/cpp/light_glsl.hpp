/*******************************************************************************
* djinterp [render]                                               light_glsl.hpp
*
* light.hpp's functions as shader text, for a program that draws on a graphics
* card.
*   A picture drawn by draw (draw.hpp) and one drawn by a card agree when both
* reckon the light alike. This text has the same functions, in GLSL ES 3.00,
* name for name in camel case and step for step; a program puts it before its
* own fragment shader and hands in the rig as a uniform. It declares no uniform,
* reads no variable but its arguments, and names no library.
*
* HOW TO USE
* ----------
*   Put light_glsl() into a fragment shader, after its precision lines. Declare
* a uniform of type Rig, fill it from a DLightRig - its lamps field by field,
* its room as nine vectors - and call surfaceShade with what a pixel shows: its
* normal, the way to the viewer, its colour, its gloss from surfaceGloss, a
* DSeen as a vec4 of m_all, m_fill, m_rim and m_room, and how much of the key
* lamp arrives: lampReach times what a shadow map leaves of it.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/light_glsl.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef DJINTERP_RENDER_LIGHT_GLSL_HPP
#define DJINTERP_RENDER_LIGHT_GLSL_HPP 1

#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root


NS_DJINTERP
namespace render3d
{

// light_glsl
/**
 * @brief The text of light.hpp's functions in GLSL ES 3.00.
 *
 * @return the text, with the types Lamp, Rig and Gloss and the functions
 *         discReach, lampReach, lampShine, roomLight, roomGlow, surfaceGloss,
 *         surfaceLight, surfaceShine and surfaceShade.
 */
D_NODISCARD inline
const char*
light_glsl() noexcept
{
    return
    "struct Lamp { vec3 toward; vec3 color; float size; float spread; };\n"
    "struct Rig { Lamp key; Lamp fill; Lamp rim; vec3 room[9]; };\n"
    "struct Gloss { float matte; vec3 shine; float blur; };\n"
    "float discReach(float cosine, float spread) {\n"
    "    float above = max(cosine + spread, 0.0);\n"
    "    return cosine > spread ? cosine : above * above / (4.0 * spread);\n"
    "}\n"
    "float lampReach(Lamp lamp, vec3 normal) {\n"
    "    return discReach(dot(lamp.toward, normal), lamp.spread);\n"
    "}\n"
    "vec3 lampShine(Lamp lamp, vec3 mirror, float blur) {\n"
    "    float angle = acos(clamp(dot(lamp.toward, mirror), -1.0, 1.0));\n"
    "    float inner = tan((lamp.size - angle) * 0.5);\n"
    "    float outer = tan(min(1.5, (lamp.size + angle) * 0.5));\n"
    "    float across = tan(lamp.size * 0.5);\n"
    "    float square = blur * blur;\n"
    "    float strip = 0.5 * (inner / sqrt(square + inner * inner) +\n"
    "                         outer / sqrt(square + outer * outer));\n"
    "    float wide = across / sqrt(square + across * across);\n"
    "    float area = lamp.spread * lamp.spread;\n"
    "    return lamp.color * (max(strip, 0.0) * wide / area);\n"
    "}\n"
    "vec3 roomLight(vec3 room[9], vec3 n) {\n"
    "    return max(vec3(0.0),\n"
    "        0.886227 * room[0] +\n"
    "        1.023328 * (room[1] * n.y + room[2] * n.z + room[3] * n.x) +\n"
    "        0.858086 * (room[4] * n.x * n.y + room[5] * n.y * n.z +\n"
    "                    room[7] * n.x * n.z) +\n"
    "        room[6] * (0.743125 * n.z * n.z - 0.247708) +\n"
    "        0.429043 * room[8] * (n.x * n.x - n.y * n.y));\n"
    "}\n"
    "vec3 roomGlow(vec3 room[9], vec3 d) {\n"
    "    return max(vec3(0.0),\n"
    "        0.886227 * room[0] +\n"
    "        1.534992 * (room[1] * d.y + room[2] * d.z + room[3] * d.x) +\n"
    "        3.432343 * (room[4] * d.x * d.y + room[5] * d.y * d.z +\n"
    "                    room[7] * d.x * d.z) +\n"
    "        0.990831 * room[6] * (3.0 * d.z * d.z - 1.0) +\n"
    "        1.716172 * room[8] * (d.x * d.x - d.y * d.y));\n"
    "}\n"
    "Gloss surfaceGloss(float roughness, float specular, float metal,\n"
    "                   vec3 color, float facing) {\n"
    "    float smoothness = 1.0 - roughness;\n"
    "    float glance = exp2(-9.28 * abs(facing));\n"
    "    float edge = min(smoothness * smoothness, glance) * smoothness +\n"
    "                 0.0425 - 0.0275 * roughness;\n"
    "    float scale = 1.04 - 0.572 * roughness - 1.04 * edge;\n"
    "    float bias = 1.04 * edge + 0.022 * roughness - 0.04;\n"
    "    float edges = min(1.0, 25.0 * specular * (1.0 + 50.0 * specular));\n"
    "    float alpha = roughness * roughness;\n"
    "    float matte = 1.0 - specular * scale - edges * bias;\n"
    "    vec3 shine = mix(vec3(specular), color, metal) * scale +\n"
    "                 mix(edges, 1.0, metal) * bias;\n"
    "    return Gloss(matte * (1.0 - metal), shine,\n"
    "                 alpha / (1.0 + 0.65 * alpha));\n"
    "}\n"
    "vec3 surfaceLight(Rig rig, vec3 normal, vec4 seen, float key) {\n"
    "    float fill = lampReach(rig.fill, normal) * seen.y;\n"
    "    float rim = lampReach(rig.rim, normal) * seen.z;\n"
    "    return seen.x * (key * rig.key.color + fill * rig.fill.color +\n"
    "                     rim * rig.rim.color +\n"
    "                     roomLight(rig.room, normal) * seen.w);\n"
    "}\n"
    "vec3 surfaceShine(Rig rig, vec3 mirror, float blur, vec4 seen,\n"
    "                  float open) {\n"
    "    return lampShine(rig.key, mirror, blur) * open +\n"
    "           lampShine(rig.fill, mirror, blur) * seen.y +\n"
    "           lampShine(rig.rim, mirror, blur) * seen.z +\n"
    "           roomGlow(rig.room, mirror) * seen.w;\n"
    "}\n"
    "vec3 surfaceShade(Rig rig, vec3 normal, vec3 viewer, vec3 color,\n"
    "                  Gloss gloss, vec4 seen, float key, float open) {\n"
    "    vec3 mirror = normal * (2.0 * dot(normal, viewer)) - viewer;\n"
    "    vec3 matte = surfaceLight(rig, normal, seen, key);\n"
    "    vec3 shine = surfaceShine(rig, mirror, gloss.blur, seen, open);\n"
    "    return matte * color * gloss.matte +\n"
    "           shine * gloss.shine * seen.x;\n"
    "}\n";
}

}  // namespace render3d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_LIGHT_GLSL_HPP
