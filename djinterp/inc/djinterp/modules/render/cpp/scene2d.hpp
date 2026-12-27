/*******************************************************************************
* djinterp [render]                                                  scene2d.hpp
*
* Pictures as what is in them, made and read in C++: c/scene2d.h's.
*   Groups end with their scope, shapes are painted in the same breath, and what
* a shape gives back is a handle on an item: which scene and which item it is,
* so it is good whatever is added after.
*   A DScene2D is a dj_scene2d that frees and copies itself, and names its
* things by numbers. DBasicScene2D is the same for a program whose names are a
* type of its own, an enum or a class (DScene2DNames), or whose struct has more
* in it than the scene (DScene2DHolder); it adds no field to what it is given.
*
* HOW TO USE
* ----------
*     DScene2D scene;
*
*     {
*         const auto door = scene.group(DOOR, { 40.0, 25.0 });
*
*         scene.rect({ 0.0, 0.0 }, { 140.0, 90.0 }, 6.0)
*              .fill(wood)
*              .line(DScene2DPaint(ink), 1.0)
*              .shadow({ 0.0, 4.0 }, 7.0, dusk);
*         scene.text({ 70.0, 50.0 }, "Door", 13.0, 600, DScene2DAnchor::middle);
*     }
*
*     scene.shows({ 0.0, 0.0 }, { 220.0, 140.0 });
*     scene.finish();
*
*     for (const DScene2DStep& at : scene)
*     {
*         ...  // at.item(), at.by, at.opacity
*     }
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/scene2d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  NAMES
    -----
    1.  A program's own
         1.  DScene2DNames
2.  PAINTS
    ------
    1.  Colours
         1.  DBasicScene2DPaint
         2.  DBasicScene2DStop
    2.  Lines
         1.  DBasicScene2DStroke
3.  ITEMS
    -----
    1.  What one is
         1.  DScene2DShape
         2.  DBasicScene2DItem
    2.  Making one
         1.  DBasicScene2DRef
         2.  DBasicScene2DGroup
    3.  Reading them
         1.  DBasicScene2DStep
         2.  DBasicScene2DWalk
4.  SCENES
    ------
    1.  What holds one
         1.  DScene2DHolder
    2.  The type
         1.  DBasicScene2D
    3.  By numbers
         1.  DScene2D
*/

#ifndef DJINTERP_RENDER_SCENE2D_HPP
#define DJINTERP_RENDER_SCENE2D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../c/util/color/color_rgb.h"  // dj_color_rgba_u8
#include "../../../cpp/djinterp.hpp"          // framework root
#include "../c/scene2d.h"                     // dj_scene2d
#include "./affine2d.hpp"                     // DAffine2D
#include "./path2d.hpp"                       // DPath2D
#include "./picture2d.hpp"                    // DPicture2D
#include "./point2d.hpp"                      // DPoint2D
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t
#include "../../../../re_std/cpp/string_view/string_view_compare.hpp"  // ==, for a text it gives
#include "../../../../re_std/cpp/string_view/string_view_typedefs.hpp"  // re_std::string_view
// std
#include <cstddef>           // std::ptrdiff_t, std::size_t
#include <initializer_list>  // std::initializer_list
#include <iterator>          // std::input_iterator_tag
#include <type_traits>       // std::enable_if, std::is_same
#include <utility>           // std::declval, std::move, std::swap


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  NAMES
//==============================================================================

// 1.1    A program's own
//------------------------------------------------------------------------------
// 1.1.1
// DScene2DNames
//   trait: how a program's own type of names is one of a scene's numbers, and
// back. This one is for numbers and enums, 0 being no name; a program whose
// names are something else specializes it.
template<typename _Name>
struct DScene2DNames
{
    /**
     * @brief A name as a number.
     *
     * @param[in] _name  the name.
     * @return the number; 0 for none.
     */
    static re_std::uint32_t number(
        const _Name& _name
    ) D_NOEXCEPT
    {
        return static_cast<re_std::uint32_t>(_name);
    }

    /**
     * @brief A number as a name.
     *
     * @param[in] _number  the number.
     * @return the name.
     */
    static _Name name(
        re_std::uint32_t _number
    ) D_NOEXCEPT
    {
        return static_cast<_Name>(_number);
    }
};


//==============================================================================
// 2.  PAINTS
//==============================================================================

// 2.1    Colours
//------------------------------------------------------------------------------
// 2.1.1
// DBasicScene2DPaint
//   struct: how a shape is filled, or its line drawn: nothing, a colour, or a
// gradient that a scene made. A token is the colour's name.
template<typename _Name>
struct DBasicScene2DPaint : public ::dj_scene2d_paint
{
    /**
     * @brief Makes no paint.
     */
    DBasicScene2DPaint() D_NOEXCEPT
        : ::dj_scene2d_paint(::d_scene2d_paint_none())
    {}

    /**
     * @brief Takes the C face's paint.
     *
     * @param[in] _of  the paint.
     */
    DBasicScene2DPaint(
        const ::dj_scene2d_paint& _of
    ) D_NOEXCEPT
        : ::dj_scene2d_paint(_of)
    {}

    /**
     * @brief Makes a paint of one colour.
     *
     * @param[in] _color  the colour.
     * @param[in] _token  its name.
     */
    DBasicScene2DPaint(
        const ::dj_color_rgba_u8& _color,
        const _Name&              _token = _Name()
    ) D_NOEXCEPT
        : ::dj_scene2d_paint(::d_scene2d_paint_solid(
              _color,
              DScene2DNames<_Name>::number(_token)))
    {}

    /**
     * @brief No paint.
     *
     * @return it.
     */
    D_NODISCARD
    static DBasicScene2DPaint none() D_NOEXCEPT
    {
        return DBasicScene2DPaint();
    }

    /**
     * @brief A paint of one colour.
     *
     * @param[in] _color  the colour.
     * @param[in] _token  its name.
     * @return it.
     */
    D_NODISCARD
    static DBasicScene2DPaint solid(
        const ::dj_color_rgba_u8& _color,
        const _Name&              _token = _Name()
    ) D_NOEXCEPT
    {
        return DBasicScene2DPaint(_color,
                                  _token);
    }

    /**
     * @brief Whether it paints nothing.
     *
     * @return `true` if so.
     */
    D_NODISCARD
    bool empty() const D_NOEXCEPT
    {
        return (kind == D_SCENE2D_PAINT_NONE);
    }
};

// 2.1.2
// DBasicScene2DStop
//   struct: a colour of a gradient, and where it is, 0 to 1.
template<typename _Name>
struct DBasicScene2DStop : public ::dj_scene2d_stop
{
    /**
     * @brief Makes a stop.
     *
     * @param[in] _at     where, 0 to 1.
     * @param[in] _color  the colour.
     * @param[in] _token  its name.
     */
    DBasicScene2DStop(
        double                    _at,
        const ::dj_color_rgba_u8& _color,
        const _Name&              _token = _Name()
    ) D_NOEXCEPT
    {
        at    = _at;
        color = _color;
        token = DScene2DNames<_Name>::number(_token);
    }
};

// 2.2    Lines
//------------------------------------------------------------------------------
// 2.2.1
// DBasicScene2DStroke
//   struct: a shape's line.
template<typename _Name>
struct DBasicScene2DStroke : public ::dj_scene2d_stroke
{
    /**
     * @brief Makes no line.
     */
    DBasicScene2DStroke() D_NOEXCEPT
        : ::dj_scene2d_stroke(::d_scene2d_stroke_of(
              ::d_scene2d_paint_none(),
              0.0))
    {}

    /**
     * @brief Takes the C face's line.
     *
     * @param[in] _of  the line.
     */
    DBasicScene2DStroke(
        const ::dj_scene2d_stroke& _of
    ) D_NOEXCEPT
        : ::dj_scene2d_stroke(_of)
    {}

    /**
     * @brief Makes a whole line, its ends cut square and its corners sharp.
     *
     * @param[in] _paint  the paint.
     * @param[in] _width  how wide.
     */
    DBasicScene2DStroke(
        const DBasicScene2DPaint<_Name>& _paint,
        double                           _width
    ) D_NOEXCEPT
        : ::dj_scene2d_stroke(::d_scene2d_stroke_of(
              _paint,
              _width))
    {}

    /**
     * @brief A whole line, its ends and its corners round.
     *
     * @param[in] _paint  the paint.
     * @param[in] _width  how wide.
     * @return it.
     */
    D_NODISCARD
    static DBasicScene2DStroke round(
        const DBasicScene2DPaint<_Name>& _paint,
        double                           _width
    ) D_NOEXCEPT
    {
        return DBasicScene2DStroke(::d_scene2d_stroke_round(_paint,
                                                            _width));
    }

    /**
     * @brief Whether it draws nothing.
     *
     * @return `true` if so.
     */
    D_NODISCARD
    bool empty() const D_NOEXCEPT
    {
        return !::d_scene2d_stroke_draws(this);
    }
};


//==============================================================================
// 3.  ITEMS
//==============================================================================

// 3.1    What one is
//------------------------------------------------------------------------------
// 3.1.1
// DScene2DShape
//   enum: what an item is.
enum class DScene2DShape
{
    group   = D_SCENE2D_SHAPE_GROUP,
    rect    = D_SCENE2D_SHAPE_RECT,
    circle  = D_SCENE2D_SHAPE_CIRCLE,
    path    = D_SCENE2D_SHAPE_PATH,
    text    = D_SCENE2D_SHAPE_TEXT,
    picture = D_SCENE2D_SHAPE_PICTURE
};

// DScene2DAnchor
//   enum: which end of a line of text is at its place.
enum class DScene2DAnchor
{
    start  = D_SCENE2D_ANCHOR_START,
    middle = D_SCENE2D_ANCHOR_MIDDLE,
    end    = D_SCENE2D_ANCHOR_END
};

// 3.1.2
// DBasicScene2DItem
//   struct: one thing in a scene, to be read: the C one, its numbers as names.
template<typename _Name>
struct DBasicScene2DItem : public ::dj_scene2d_item
{
    /**
     * @brief What it is.
     *
     * @return it.
     */
    D_NODISCARD
    DScene2DShape shape() const D_NOEXCEPT
    {
        return static_cast<DScene2DShape>( ::dj_scene2d_item::shape);
    }

    /**
     * @brief Its own name.
     *
     * @return it.
     */
    D_NODISCARD
    _Name id() const D_NOEXCEPT
    {
        return DScene2DNames<_Name>::name( ::dj_scene2d_item::id);
    }

    /**
     * @brief The thing it shows.
     *
     * @return it.
     */
    D_NODISCARD
    _Name ref() const D_NOEXCEPT
    {
        return DScene2DNames<_Name>::name( ::dj_scene2d_item::ref);
    }

    /**
     * @brief Which part of that it is.
     *
     * @return it.
     */
    D_NODISCARD
    _Name role() const D_NOEXCEPT
    {
        return DScene2DNames<_Name>::name( ::dj_scene2d_item::role);
    }

    /**
     * @brief Where its text came from.
     *
     * @return it.
     */
    D_NODISCARD
    _Name key() const D_NOEXCEPT
    {
        return DScene2DNames<_Name>::name( ::dj_scene2d_item::key);
    }

    /**
     * @brief The class a page gives it.
     *
     * @return it.
     */
    D_NODISCARD
    _Name cls() const D_NOEXCEPT
    {
        return DScene2DNames<_Name>::name( ::dj_scene2d_item::cls);
    }

    /**
     * @brief Where it is.
     *
     * @return the place.
     */
    D_NODISCARD
    DPoint2D at() const D_NOEXCEPT
    {
        return DPoint2D(x,
                        y);
    }

    /**
     * @brief How large it is.
     *
     * @return its width and its height.
     */
    D_NODISCARD
    DPoint2D size() const D_NOEXCEPT
    {
        return DPoint2D(width,
                        height);
    }
};

// 3.2    Making one
//------------------------------------------------------------------------------
// 3.2.1
// DBasicScene2DRef
//   class: a handle on an item being made: each function sets a thing of it and
// gives the handle back. It is which scene and which item, so it is good
// whatever is added after.
template<typename _Name>
class DBasicScene2DRef : public ::dj_scene2d_ref
{
public:
    // paint_type, stroke_type
    //   types: a paint and a line, named as the scene's things are.
    typedef DBasicScene2DPaint<_Name>  paint_type;
    typedef DBasicScene2DStroke<_Name> stroke_type;

    /**
     * @brief Makes a handle on an item of a scene.
     *
     * @param[in,out] _scene  the scene.
     * @param[in]     _item   the item.
     */
    DBasicScene2DRef(
        ::dj_scene2d&            _scene,
        const ::dj_scene2d_item* _item
    ) D_NOEXCEPT
        : ::dj_scene2d_ref(::d_scene2d_ref_of(&_scene,
                                                 _item))
    {}

    /**
     * @brief The C face's own item.
     *
     * @return it, good until the next is added.
     */
    D_NODISCARD
    ::dj_scene2d_item& raw() const D_NOEXCEPT
    {
        return *::d_scene2d_ref_get(*this);
    }

    /**
     * @brief Fills it.
     *
     * @param[in] _paint  the paint.
     * @return this handle.
     */
    DBasicScene2DRef& fill(
        const paint_type& _paint
    ) D_NOEXCEPT
    {
        raw().fill = _paint;

        return *this;
    }

    /**
     * @brief Fills it with a colour.
     *
     * @param[in] _color  the colour.
     * @param[in] _token  its name.
     * @return this handle.
     */
    DBasicScene2DRef& fill(
        const ::dj_color_rgba_u8& _color,
        const _Name&              _token = _Name()
    ) D_NOEXCEPT
    {
        raw().fill = paint_type(_color,
                                _token);

        return *this;
    }

    /**
     * @brief Draws its line.
     *
     * @param[in] _stroke  the line.
     * @return this handle.
     */
    DBasicScene2DRef& line(
        const stroke_type& _stroke
    ) D_NOEXCEPT
    {
        raw().stroke = _stroke;

        return *this;
    }

    /**
     * @brief Draws a whole line.
     *
     * @param[in] _paint  the paint.
     * @param[in] _width  how wide.
     * @return this handle.
     */
    DBasicScene2DRef& line(
        const paint_type& _paint,
        double            _width
    ) D_NOEXCEPT
    {
        raw().stroke = stroke_type(_paint,
                                   _width);

        return *this;
    }

    /**
     * @brief Breaks its line into dashes.
     *
     * @param[in] _lengths  what is drawn and what is not, by turns.
     * @return this handle.
     */
    DBasicScene2DRef& dash(
        std::initializer_list<double> _lengths
    )
    {
        ::d_scene2d_dash(scene,
                         &raw().stroke,
                         _lengths.begin(),
                         static_cast<re_std::uint32_t>(_lengths.size()));

        return *this;
    }

    /**
     * @brief Gives it a shadow.
     *
     * @param[in] _by     how far off it is.
     * @param[in] _blur   how far it spreads.
     * @param[in] _color  its colour.
     * @return this handle.
     */
    DBasicScene2DRef& shadow(
        const ::dj_point2d&       _by,
        double                    _blur,
        const ::dj_color_rgba_u8& _color
    )
    {
        ::d_scene2d_shadow(scene,
                           &raw(),
                           _by.x,
                           _by.y,
                           _blur,
                           _color);

        return *this;
    }

    /**
     * @brief Makes each corner of a box as round as it is given.
     *
     * @param[in] _a  the near corner, then clockwise.
     * @param[in] _b  the second.
     * @param[in] _c  the third.
     * @param[in] _d  the last.
     * @return this handle.
     */
    DBasicScene2DRef& corners(
        double _a,
        double _b,
        double _c,
        double _d
    )
    {
        ::d_scene2d_corners(scene,
                            &raw(),
                            _a,
                            _b,
                            _c,
                            _d);

        return *this;
    }

    /**
     * @brief Makes it as clear as it is given.
     *
     * @param[in] _part  1 for one that hides what is behind it.
     * @return this handle.
     */
    DBasicScene2DRef& opacity(
        double _part
    ) D_NOEXCEPT
    {
        raw().opacity = _part;

        return *this;
    }

    /**
     * @brief Says what it shows.
     *
     * @param[in] _ref  the thing.
     * @return this handle.
     */
    DBasicScene2DRef& ref(
        const _Name& _ref
    ) D_NOEXCEPT
    {
        raw().ref = DScene2DNames<_Name>::number(_ref);

        return *this;
    }

    /**
     * @brief Says which part of that it is.
     *
     * @param[in] _role  the part.
     * @return this handle.
     */
    DBasicScene2DRef& role(
        const _Name& _role
    ) D_NOEXCEPT
    {
        raw().role = DScene2DNames<_Name>::number(_role);

        return *this;
    }

    /**
     * @brief Says where its text came from.
     *
     * @param[in] _key  where.
     * @return this handle.
     */
    DBasicScene2DRef& key(
        const _Name& _key
    ) D_NOEXCEPT
    {
        raw().key = DScene2DNames<_Name>::number(_key);

        return *this;
    }

    /**
     * @brief Names it.
     *
     * @param[in] _id  a name no other has.
     * @return this handle.
     */
    DBasicScene2DRef& id(
        const _Name& _id
    ) D_NOEXCEPT
    {
        raw().id = DScene2DNames<_Name>::number(_id);

        return *this;
    }

    /**
     * @brief Says which class a page gives it.
     *
     * @param[in] _class  the class.
     * @return this handle.
     */
    DBasicScene2DRef& cls(
        const _Name& _class
    ) D_NOEXCEPT
    {
        raw().cls = DScene2DNames<_Name>::number(_class);

        return *this;
    }

    /**
     * @brief Says whether a pointer can pick it.
     *
     * @param[in] _can  `true` if so.
     * @return this handle.
     */
    DBasicScene2DRef& hit(
        bool _can = true
    ) D_NOEXCEPT
    {
        raw().hit = _can;

        return *this;
    }

    /**
     * @brief Says how heavy its letters are.
     *
     * @param[in] _weight  400 for regular, 700 for bold.
     * @return this handle.
     */
    DBasicScene2DRef& weight(
        int _weight
    ) D_NOEXCEPT
    {
        raw().weight = _weight;

        return *this;
    }

    /**
     * @brief Says which end of its text is at its place.
     *
     * @param[in] _anchor  the end.
     * @return this handle.
     */
    DBasicScene2DRef& anchored(
        DScene2DAnchor _anchor
    ) D_NOEXCEPT
    {
        raw().anchor = static_cast< ::dj_scene2d_anchor>(_anchor);

        return *this;
    }
};

// 3.2.2
// DBasicScene2DGroup
//   class: a group that ends with its scope. What is added while it is there is
// in it. It is its item, and nobody's once it has ended.
template<typename _Name>
class DBasicScene2DGroup : public DBasicScene2DRef<_Name>
{
public:
    // ref_type
    //   type: the handle it is.
    typedef DBasicScene2DRef<_Name> ref_type;

    /**
     * @brief Begins a group.
     *
     * @param[in,out] _scene  the scene.
     * @param[in]     _ref    what it shows.
     * @param[in]     _at     how far it is moved.
     */
    DBasicScene2DGroup(
        ::dj_scene2d&       _scene,
        const _Name&        _ref,
        const ::dj_point2d& _at
    )
        : ref_type(_scene,
                   ::d_scene2d_begin(&_scene,
                                     DScene2DNames<_Name>::number(_ref),
                                     _at.x,
                                     _at.y))
    {}

    /**
     * @brief Takes another handle on the same group, which is then of none.
     *
     * @param[in,out] _other  the other.
     */
    DBasicScene2DGroup(
        DBasicScene2DGroup&& _other
    ) D_NOEXCEPT
        : ref_type(_other)
    {
        _other.scene = nullptr;
    }

    DBasicScene2DGroup(const DBasicScene2DGroup&)            = delete;
    DBasicScene2DGroup& operator=(const DBasicScene2DGroup&) = delete;
    DBasicScene2DGroup& operator=(DBasicScene2DGroup&&)      = delete;

    /**
     * @brief Ends the group.
     */
    ~DBasicScene2DGroup()
    {
        end();
    }

    /**
     * @brief Ends the group before its scope does.
     */
    void end() D_NOEXCEPT
    {
        if (this->scene != nullptr)
        {
            ::d_scene2d_end(this->scene);
            this->scene = nullptr;
        }

        return;
    }

    /**
     * @brief Says which part of what it shows it is.
     *
     * @param[in] _role  the part.
     * @return this group.
     */
    D_NODISCARD
    DBasicScene2DGroup&& role(
        const _Name& _role
    )  &&
    {
        ref_type::role(_role);

        return std::move(*this);
    }

    /**
     * @brief Says whether a pointer can pick it.
     *
     * @param[in] _can  `true` if so.
     * @return this group.
     */
    D_NODISCARD
    DBasicScene2DGroup&& hit(
        bool _can = true
    )  &&
    {
        ref_type::hit(_can);

        return std::move(*this);
    }

    /**
     * @brief Makes all that is in it as clear as it is given.
     *
     * @param[in] _part  1 for one that hides what is behind it.
     * @return this group.
     */
    D_NODISCARD
    DBasicScene2DGroup&& opacity(
        double _part
    )  &&
    {
        ref_type::opacity(_part);

        return std::move(*this);
    }

    /**
     * @brief Says which class a page gives it.
     *
     * @param[in] _class  the class.
     * @return this group.
     */
    D_NODISCARD
    DBasicScene2DGroup&& cls(
        const _Name& _class
    )  &&
    {
        ref_type::cls(_class);

        return std::move(*this);
    }

    /**
     * @brief Holds what is in it to a box of its own, from its near corner.
     *
     * @param[in] _size    how wide and how high.
     * @param[in] _radius  how round its corners are.
     * @return this group.
     */
    D_NODISCARD
    DBasicScene2DGroup&& clip(
        const ::dj_point2d& _size,
        double              _radius = 0.0
    )  &&
    {
        ::d_scene2d_clip(&this->raw(),
                         _size.x,
                         _size.y,
                         _radius);

        return std::move(*this);
    }

    /**
     * @brief Turns, stretches or slants what is in it.
     *
     * @param[in] _by  the transform.
     * @return this group.
     */
    D_NODISCARD
    DBasicScene2DGroup&& turned(
        const ::dj_affine2d& _by
    )  &&
    {
        ::d_scene2d_transform(this->scene,
                              &this->raw(),
                              _by);

        return std::move(*this);
    }

    /**
     * @brief The group as the item it is.
     *
     * @return it.
     */
    D_NODISCARD
    ref_type& item() D_NOEXCEPT
    {
        return *this;
    }
};

// 3.3    Reading them
//------------------------------------------------------------------------------
// 3.3.1
// DBasicScene2DStep
//   struct: where a walk is: an item, from its space to the target's, and how
// clear it is with all it is in. A group is come to twice, before what is in it
// and after, when leaves is true.
template<typename _Name>
struct DBasicScene2DStep : public ::dj_scene2d_walk
{
    // item_type
    //   type: an item, named as the scene's things are.
    typedef DBasicScene2DItem<_Name> item_type;

    /**
     * @brief The item it is at.
     *
     * @return it.
     */
    D_NODISCARD
    const item_type& item() const D_NOEXCEPT
    {
        return *static_cast<const item_type*>( ::dj_scene2d_walk::item);
    }

    /**
     * @brief From the item's space to the target's.
     *
     * @return the transform.
     */
    D_NODISCARD
    DAffine2D transform() const D_NOEXCEPT
    {
        return DAffine2D(by);
    }
};

// 3.3.2
// DBasicScene2DWalk
//   class: a scene from its beginning to its end, for a range's loop, which is
// where it is at.
template<typename _Name>
class DBasicScene2DWalk : public DBasicScene2DStep<_Name>
{
public:
    // step_type
    //   type: where it is at.
    typedef DBasicScene2DStep<_Name> step_type;

    // iterator
    //   class: the walk, one step after another.
    class iterator
    {
    public: typedef step_type               value_type;
        typedef step_type&              reference;
        typedef step_type*              pointer;
        typedef std::ptrdiff_t          difference_type;
        typedef std::input_iterator_tag iterator_category;

        /**
         * @brief Makes the end of any walk.
         */
        iterator() D_NOEXCEPT
            : m_step(nullptr)
        {}

        /**
         * @brief Begins at the first step of a walk.
         *
         * @param[in] _step  the walk.
         */
        explicit
        iterator(
            step_type* _step
        ) D_NOEXCEPT
            : m_step(_step)
        {
            ++*this;
        }

        /**
         * @brief Where it is.
         *
         * @return the step.
         */
        reference operator*() const D_NOEXCEPT
        {
            return *m_step;
        }

        /**
         * @brief Goes on to the next step.
         *
         * @return this iterator.
         */
        iterator& operator++() D_NOEXCEPT
        {
            m_step = ::d_scene2d_walk_next(m_step) ? m_step : nullptr;

            return *this;
        }

        /**
         * @brief Whether both are at one place.
         *
         * @param[in] _other  the other.
         * @return `true` if so.
         */
        bool operator==(
            const iterator& _other
        ) const D_NOEXCEPT
        {
            return (m_step == _other.m_step);
        }

        /**
         * @brief Whether they are at two.
         *
         * @param[in] _other  the other.
         * @return `true` if so.
         */
        bool operator!=(
            const iterator& _other
        ) const D_NOEXCEPT
        {
            return (m_step != _other.m_step);
        }

    private: step_type* m_step;
    };

    /**
     * @brief Begins reading a scene.
     *
     * @param[in] _scene  the scene, finished.
     * @param[in] _base   from the scene's space to the target's.
     */
    explicit
    DBasicScene2DWalk(
        const ::dj_scene2d&  _scene,
        const ::dj_affine2d& _base  = ::d_affine2d_identity()
    ) D_NOEXCEPT
    {
        ::d_scene2d_walk_begin(this,
                               &_scene,
                               _base);
    }

    /**
     * @brief Begins reading one item of a scene, and all that is in it.
     *
     * @param[in] _scene  the scene, finished.
     * @param[in] _item   the item; not the group of them all.
     * @param[in] _base   from the space the item is in to the target's.
     */
    DBasicScene2DWalk(
        const ::dj_scene2d&      _scene,
        const ::dj_scene2d_item& _item,
        const ::dj_affine2d&     _base  = ::d_affine2d_identity()
    ) D_NOEXCEPT
    {
        ::d_scene2d_walk_begin_item(this,
                                    &_scene,
                                    &_item,
                                    _base);
    }

    /**
     * @brief Its first step.
     *
     * @return it.
     */
    D_NODISCARD
    iterator begin() D_NOEXCEPT
    {
        return iterator(this);
    }

    /**
     * @brief Its end.
     *
     * @return it.
     */
    D_NODISCARD
    iterator end() D_NOEXCEPT
    {
        return iterator();
    }

    /**
     * @brief Passes over what is in the group it is at.
     */
    void skip() D_NOEXCEPT
    {
        ::d_scene2d_walk_skip(this);

        return;
    }
};


//==============================================================================
// 4.  SCENES
//==============================================================================

// 4.1    What holds one
//------------------------------------------------------------------------------
// 4.1.1
// DScene2DHolder
//   struct: what a DBasicScene2D is made of: the type it derives from, and how
// that is begun, freed, emptied and copied. This one is a scene and nothing
// else; a program whose struct has a scene in it, and more beside, gives one of
// its own.
struct DScene2DHolder
{
    // type
    //   type: what holds the scene.
    typedef ::dj_scene2d type;

    /**
     * @brief The scene in it.
     *
     * @param[in] _held  what holds it.
     * @return it.
     */
    static ::dj_scene2d& scene(
        type& _held
    ) D_NOEXCEPT
    {
        return _held;
    }

    /**
     * @brief The scene in it, to be read.
     *
     * @param[in] _held  what holds it.
     * @return it.
     */
    static const ::dj_scene2d& scene(
        const type& _held
    ) D_NOEXCEPT
    {
        return _held;
    }

    /**
     * @brief Makes an empty one.
     *
     * @param[out] _held  what holds it.
     */
    static void init(
        type& _held
    ) D_NOEXCEPT
    {
        ::d_scene2d_init(&_held);

        return;
    }

    /**
     * @brief Frees its memory, and leaves it empty.
     *
     * @param[in,out] _held  what holds it.
     */
    static void release(
        type& _held
    ) D_NOEXCEPT
    {
        ::d_scene2d_release(&_held);

        return;
    }

    /**
     * @brief Empties it, and keeps its memory.
     *
     * @param[in,out] _held  what holds it.
     */
    static void clear(
        type& _held
    ) D_NOEXCEPT
    {
        ::d_scene2d_clear(&_held);

        return;
    }

    /**
     * @brief Copies one.
     *
     * @param[out] _out   receives the copy.
     * @param[in]  _from  the other.
     * @return `true`, or `false` without memory, the copy empty.
     */
    static bool copy(
        type&       _out,
        const type& _from
    ) D_NOEXCEPT
    {
        return ::d_scene2d_copy(&_out,
                                &_from);
    }
};

// 4.2    The type
//------------------------------------------------------------------------------
// 4.2.1
// DBasicScene2D
//   class: a picture being made, and then read: what holds a C scene, freed
// when it goes.
template<typename _Holder,
         typename _Name>
class DBasicScene2D : public _Holder::type
{
public:
    // held_type, name_type
    //   types: what it derives from, and what its things are named by.
    typedef typename _Holder::type held_type;
    typedef _Name                  name_type;

    // paint_type to walk_type
    //   types: a scene's parts, named as its things are.
    typedef DBasicScene2DPaint<_Name>  paint_type;
    typedef DBasicScene2DStop<_Name>   stop_type;
    typedef DBasicScene2DStroke<_Name> stroke_type;
    typedef DBasicScene2DItem<_Name>   item_type;
    typedef DBasicScene2DRef<_Name>    ref_type;
    typedef DBasicScene2DGroup<_Name>  group_type;
    typedef DBasicScene2DStep<_Name>   step_type;
    typedef DBasicScene2DWalk<_Name>   walk_type;

    // asks_for_scene
    //   trait: whether _To is a C scene, and what holds this one is not.
    template<typename _To>
    struct asks_for_scene
        : std::enable_if<( (std::is_same<_To, ::dj_scene2d>::value) &&
                           (!std::is_same<held_type, ::dj_scene2d>::value) )>
    {};

    /**
     * @brief Makes an empty scene, which holds no memory.
     */
    DBasicScene2D() D_NOEXCEPT
    {
        _Holder::init(*this);
    }

    /**
     * @brief Copies a scene.
     *
     * @param[in] _other  the other. Without memory the copy is empty.
     */
    DBasicScene2D(
        const DBasicScene2D& _other
    )
        : held_type()
    {
        _Holder::init(*this);
        (void)_Holder::copy(*this,
                            _other);
    }

    /**
     * @brief Takes another scene's memory, leaving it empty.
     *
     * @param[in,out] _other  the other.
     */
    DBasicScene2D(
        DBasicScene2D&& _other
    ) D_NOEXCEPT
        : held_type(static_cast<const held_type&>(_other))
    {
        _Holder::init(_other);
    }

    /**
     * @brief Frees the scene.
     */
    ~DBasicScene2D()
    {
        _Holder::release(*this);
    }

    /**
     * @brief Takes another scene: a copy of it, or, where it is given up, the
     *        scene itself.
     *
     * @param[in] _other  the other.
     * @return this scene.
     */
    DBasicScene2D& operator=(
        DBasicScene2D _other
    ) D_NOEXCEPT
    {
        swap(_other);

        return *this;
    }

    /**
     * @brief Exchanges two scenes.
     *
     * @param[in,out] _other  the other.
     */
    void swap(
        DBasicScene2D& _other
    ) D_NOEXCEPT
    {
        std::swap(static_cast<held_type&>(*this),
                  static_cast<held_type&>(_other));

        return;
    }

    /**
     * @brief The C face's own scene.
     *
     * @return it.
     */
    D_NODISCARD
    ::dj_scene2d& raw() D_NOEXCEPT
    {
        return _Holder::scene(*this);
    }

    /**
     * @brief The C face's own scene, to be read.
     *
     * @return it.
     */
    D_NODISCARD
    const ::dj_scene2d& raw() const D_NOEXCEPT
    {
        return _Holder::scene(*this);
    }

    /**
     * @brief The C face's own scene, where what asks for one is given what
     *        holds it: a scene that is the C one already is given as it is.
     *
     * @tparam _To  dj_scene2d; no other is converted to.
     * @return it, to be read.
     */
    template<typename _To,
             typename = typename asks_for_scene<_To>::type>
    operator const _To&() const D_NOEXCEPT
    {
        return raw();
    }

    /**
     * @brief Empties the scene, and keeps its memory for the next.
     */
    void clear() D_NOEXCEPT
    {
        _Holder::clear(*this);

        return;
    }

    /**
     * @brief Whether there was memory for all of it.
     *
     * @return `true` if so.
     */
    D_NODISCARD
    bool whole() const D_NOEXCEPT
    {
        return ::d_scene2d_is_whole(&raw());
    }

    // ---- what it says of itself ---------------------------------------------

    /**
     * @brief What it is called.
     *
     * @return its title, good until text is added.
     */
    D_NODISCARD
    re_std::string_view title() const
    {
        return re_std::string_view(::d_scene2d_title(&raw()));
    }

    /**
     * @brief Says what it is called.
     *
     * @param[in] _text  the title, UTF-8, which is copied.
     * @return this scene.
     */
    DBasicScene2D& title(
        re_std::string_view _text
    )
    {
        ::d_scene2d_set_title(&raw(),
                              _text.data(),
                              _text.size());

        return *this;
    }

    /**
     * @brief Which family of letters it is written in.
     *
     * @return the family, good until text is added.
     */
    D_NODISCARD
    re_std::string_view font() const
    {
        return re_std::string_view(::d_scene2d_font(&raw()));
    }

    /**
     * @brief Says which family of letters it is written in.
     *
     * @param[in] _family  the family as a style sheet names it, which is
     *                     copied.
     * @return this scene.
     */
    DBasicScene2D& font(
        re_std::string_view _family
    )
    {
        ::d_scene2d_set_font(&raw(),
                             _family.data(),
                             _family.size());

        return *this;
    }

    /**
     * @brief What is under it all.
     *
     * @return the paint.
     */
    D_NODISCARD
    paint_type background() const D_NOEXCEPT
    {
        return paint_type(raw().background);
    }

    /**
     * @brief Says what is under it all.
     *
     * @param[in] _paint  the paint.
     * @return this scene.
     */
    DBasicScene2D& background(
        const paint_type& _paint
    ) D_NOEXCEPT
    {
        raw().background = _paint;

        return *this;
    }

    /**
     * @brief The part of the plane it shows.
     *
     * @return the box.
     */
    D_NODISCARD
    ::dj_rect2d view() const D_NOEXCEPT
    {
        return ::d_scene2d_view(&raw());
    }

    /**
     * @brief The near corner of what it shows.
     *
     * @return it.
     */
    D_NODISCARD
    DPoint2D origin() const D_NOEXCEPT
    {
        return DPoint2D(raw().x,
                        raw().y);
    }

    /**
     * @brief How large what it shows is.
     *
     * @return its width and its height.
     */
    D_NODISCARD
    DPoint2D size() const D_NOEXCEPT
    {
        return DPoint2D(raw().width,
                        raw().height);
    }

    /**
     * @brief Says which part of the plane it shows.
     *
     * @param[in] _origin  its near corner.
     * @param[in] _size    its width and its height.
     * @return this scene.
     */
    DBasicScene2D& shows(
        const ::dj_point2d& _origin,
        const ::dj_point2d& _size
    ) D_NOEXCEPT
    {
        ::d_scene2d_set_view(&raw(),
                             _origin.x,
                             _origin.y,
                             _size.x,
                             _size.y);

        return *this;
    }

    /**
     * @brief Ends what is open, and works out where everything is.
     *
     * @return `true` if everything added is there.
     */
    bool finish() D_NOEXCEPT
    {
        return ::d_scene2d_finish(&raw());
    }

    // ---- what is in it ------------------------------------------------------

    /**
     * @brief Begins a group, for as long as what is given is there.
     *
     * @param[in] _ref  what it shows.
     * @param[in] _at   how far it is moved.
     * @return the group.
     */
    D_NODISCARD
    group_type group(
        const _Name&        _ref = _Name(),
        const ::dj_point2d& _at  = DPoint2D()
    )
    {
        return group_type(raw(),
                          _ref,
                          _at);
    }

    /**
     * @brief Adds a box.
     *
     * @param[in] _at      its near corner.
     * @param[in] _size    its width and its height.
     * @param[in] _radius  how round its corners are.
     * @return a handle on it.
     */
    ref_type rect(
        const ::dj_point2d& _at,
        const ::dj_point2d& _size,
        double              _radius = 0.0
    )
    {
        return made(::d_scene2d_rect(&raw(),
                                     _at.x,
                                     _at.y,
                                     _size.x,
                                     _size.y,
                                     _radius));
    }

    /**
     * @brief Adds a circle.
     *
     * @param[in] _middle  its middle.
     * @param[in] _radius  its radius.
     * @return a handle on it.
     */
    ref_type circle(
        const ::dj_point2d& _middle,
        double              _radius
    )
    {
        return made(::d_scene2d_circle(&raw(),
                                       _middle.x,
                                       _middle.y,
                                       _radius));
    }

    /**
     * @brief Adds a path.
     *
     * @param[in] _path  the path, which is copied.
     * @return a handle on it.
     */
    ref_type shape(
        const ::dj_path2d& _path
    )
    {
        return made(::d_scene2d_path(&raw(),
                                     &_path));
    }

    /**
     * @brief Adds a straight line.
     *
     * @param[in] _from  where it begins.
     * @param[in] _to    where it ends.
     * @return a handle on it.
     */
    ref_type segment(
        const ::dj_point2d& _from,
        const ::dj_point2d& _to
    )
    {
        return made(::d_scene2d_line(&raw(),
                                     _from.x,
                                     _from.y,
                                     _to.x,
                                     _to.y));
    }

    /**
     * @brief Adds straight lines through any run of points.
     *
     * @tparam _Points  a range of points.
     * @param[in] _points  the points.
     * @param[in] _closed  whether the last is joined to the first.
     * @return a handle on it.
     */
    template<typename _Points>
    ref_type polyline(
        const _Points& _points,
        bool           _closed = false
    )
    {
        DPath2D lines;
        bool    first = true;

        for (const ::dj_point2d each : _points)
        {
            if (first)
            {
                lines.move_to(each.x,
                              each.y);
            }
            else
            {
                lines.line_to(each.x,
                              each.y);
            }

            first = false;
        }

        if ( (_closed) &&
             (!first) )
        {
            lines.close();
        }

        return shape(lines);
    }

    /**
     * @brief Adds a line of text.
     *
     * @param[in] _at      where its anchor is, on its baseline.
     * @param[in] _text    the text, UTF-8.
     * @param[in] _em      its size.
     * @param[in] _weight  its weight.
     * @param[in] _anchor  which end of it is there.
     * @return a handle on it.
     */
    ref_type text(
        const ::dj_point2d& _at,
        re_std::string_view _text,
        double              _em,
        int                 _weight = 400,
        DScene2DAnchor      _anchor = DScene2DAnchor::start
    )
    {
        const ::dj_scene2d_anchor anchor =
            static_cast< ::dj_scene2d_anchor>(_anchor);

        return made(::d_scene2d_text(&raw(),
                                     _at.x,
                                     _at.y,
                                     _text.data(),
                                     _text.size(),
                                     _em,
                                     _weight,
                                     anchor));
    }

    /**
     * @brief Adds a line of text, cut to a width with an ellipsis.
     *
     * @param[in] _at      where its anchor is, on its baseline.
     * @param[in] _text    the text, UTF-8.
     * @param[in] _em      its size.
     * @param[in] _width   the width there is.
     * @param[in] _weight  its weight.
     * @param[in] _anchor  which end of it is there.
     * @return a handle on it.
     */
    ref_type text_within(
        const ::dj_point2d& _at,
        re_std::string_view _text,
        double              _em,
        double              _width,
        int                 _weight = 400,
        DScene2DAnchor      _anchor = DScene2DAnchor::start
    )
    {
        const ::dj_scene2d_anchor anchor =
            static_cast< ::dj_scene2d_anchor>(_anchor);

        return made(::d_scene2d_text_within(&raw(),
                                            _at.x,
                                            _at.y,
                                            _text.data(),
                                            _text.size(),
                                            _em,
                                            _weight,
                                            anchor,
                                            _width));
    }

    /**
     * @brief Adds pixels, which are copied.
     *
     * @param[in] _at      its near corner.
     * @param[in] _size    its width and its height.
     * @param[in] _pixels  the pixels.
     * @param[in] _smooth  whether they are smoothed.
     * @return a handle on it.
     */
    ref_type picture(
        const ::dj_point2d&   _at,
        const ::dj_point2d&   _size,
        const ::dj_surface2d& _pixels,
        bool                  _smooth = true
    )
    {
        DPicture2D image(_pixels,
                         _smooth);

        // one there was no memory for is a picture of nothing
        raw().lost = ( (raw().lost) ||
                       (image.empty()) );

        return made(::d_scene2d_picture(&raw(),
                                        _at.x,
                                        _at.y,
                                        _size.x,
                                        _size.y,
                                        &image));
    }

    /**
     * @brief Adds a picture, which the scene takes.
     *
     * @param[in]     _at       its near corner.
     * @param[in]     _size     its width and its height.
     * @param[in,out] _picture  the picture.
     * @return a handle on it.
     */
    ref_type picture(
        const ::dj_point2d& _at,
        const ::dj_point2d& _size,
        ::dj_picture2d&&    _picture
    )
    {
        return made(::d_scene2d_picture(&raw(),
                                        _at.x,
                                        _at.y,
                                        _size.x,
                                        _size.y,
                                        &_picture));
    }

    /**
     * @brief Adds a picture that a function draws.
     *
     * @tparam _Draw  what draws, called as bool(dj_surface2d&), any number of
     *                times and on any thread, and copied with the scene.
     *
     * @param[in] _at    its near corner.
     * @param[in] _size  its width and its height.
     * @param[in] _draw  the function.
     * @return a handle on it.
     */
    template<typename _Draw,
             typename = decltype(std::declval<const _Draw&>()(
                                     std::declval< ::dj_surface2d&>()))>
    ref_type picture(
        const ::dj_point2d& _at,
        const ::dj_point2d& _size,
        _Draw               _draw
    )
    {
        DPicture2D image = picture2d_of(std::move(_draw));

        return made(::d_scene2d_picture(&raw(),
                                        _at.x,
                                        _at.y,
                                        _size.x,
                                        _size.y,
                                        &image));
    }

    /**
     * @brief Makes a gradient along a line.
     *
     * @param[in] _stops     its colours.
     * @param[in] _from      where it begins, in parts of the shape's own box.
     * @param[in] _to        where it ends, likewise.
     * @param[in] _in_space  whether the points are the space's the shape is in,
     *                       and not parts of its box.
     * @return the paint, for this scene.
     */
    D_NODISCARD
    paint_type linear(
        std::initializer_list<stop_type> _stops,
        const ::dj_point2d&              _from     = DPoint2D(),
        const ::dj_point2d&              _to       = DPoint2D(0.0,
                                                              1.0),
        bool                             _in_space = false
    )
    {
        return gradient(_stops,
                        _from,
                        _to,
                        0.0,
                        false,
                        _in_space);
    }

    /**
     * @brief Makes a gradient out from a point.
     *
     * @param[in] _stops     its colours.
     * @param[in] _middle    where it begins, in parts of the shape's own box.
     * @param[in] _radius    how far out it goes, likewise.
     * @param[in] _in_space  whether they are the space's the shape is in, and
     *                       not parts of its box.
     * @return the paint, for this scene.
     */
    D_NODISCARD
    paint_type radial(
        std::initializer_list<stop_type> _stops,
        const ::dj_point2d&              _middle   = DPoint2D(0.5,
                                                              0.5),
        double                           _radius   = 0.5,
        bool                             _in_space = false
    )
    {
        return gradient(_stops,
                        _middle,
                        _middle,
                        _radius,
                        true,
                        _in_space);
    }

    // ---- reading it ---------------------------------------------------------
    // steps
    //   class: every item from the first drawn to the last, and where it is.
    // The end is of no scene.
    class steps : public step_type
    {
    public:
        /**
         * @brief Makes the end of any scene.
         */
        steps() D_NOEXCEPT
            : step_type()
        {}

        /**
         * @brief Begins at the first item of a scene.
         *
         * @param[in] _scene  the scene, finished.
         */
        explicit
        steps(
            const ::dj_scene2d& _scene
        ) D_NOEXCEPT
        {
            ::d_scene2d_walk_begin(this,
                                   &_scene,
                                   ::d_affine2d_identity());
            ++*this;
        }

        /**
         * @brief Where it is.
         *
         * @return the step.
         */
        step_type& operator*() D_NOEXCEPT
        {
            return *this;
        }

        /**
         * @brief Where it is, to be read.
         *
         * @return the step.
         */
        const step_type& operator*() const D_NOEXCEPT
        {
            return *this;
        }

        /**
         * @brief Goes on to the next step.
         *
         * @return this one.
         */
        steps& operator++() D_NOEXCEPT
        {
            if (!::d_scene2d_walk_next(this))
            {
                ::dj_scene2d_walk::scene = nullptr;
            }

            return *this;
        }

        /**
         * @brief Whether they are at two places.
         *
         * @param[in] _other  the other.
         * @return `true` if so.
         */
        bool operator!=(
            const steps& _other
        ) const D_NOEXCEPT
        {
            return ( ::dj_scene2d_walk::scene !=
                     _other.::dj_scene2d_walk::scene);
        }
    };

    /**
     * @brief The first step.
     *
     * @return it.
     */
    D_NODISCARD
    steps begin() const D_NOEXCEPT
    {
        return steps(raw());
    }

    /**
     * @brief The end.
     *
     * @return it.
     */
    D_NODISCARD
    steps end() const D_NOEXCEPT
    {
        return steps();
    }

    /**
     * @brief How many items there are, the group of them all counted.
     *
     * @return how many.
     */
    D_NODISCARD
    std::size_t item_count() const D_NOEXCEPT
    {
        return raw().item_count;
    }

    /**
     * @brief An item, in the order they are drawn.
     *
     * @param[in] _at  which, from 0.
     * @return it.
     */
    D_NODISCARD
    const item_type& at(
        std::size_t _at
    ) const D_NOEXCEPT
    {
        return static_cast<const item_type&>(raw().items[_at]);
    }

    /**
     * @brief The letters of a text.
     *
     * @param[in] _item  the item.
     * @return them.
     */
    D_NODISCARD
    re_std::string_view text_of(
        const ::dj_scene2d_item& _item
    ) const
    {
        return re_std::string_view(::d_scene2d_text_of(&raw(),
                                                       &_item));
    }

    /**
     * @brief The lines of a path.
     *
     * @param[in] _item  the item.
     * @return the path, which borrows the scene's memory: only to be read.
     */
    D_NODISCARD
    ::dj_path2d path_of(
        const ::dj_scene2d_item& _item
    ) const D_NOEXCEPT
    {
        return ::d_scene2d_path_of(&raw(),
                                   &_item);
    }

    /**
     * @brief From the space an item is in to the scene's own.
     *
     * @param[in] _item  the item.
     * @return the transform.
     */
    D_NODISCARD
    DAffine2D space_of(
        const ::dj_scene2d_item& _item
    ) const D_NOEXCEPT
    {
        return DAffine2D(::d_scene2d_space_of(&raw(),
                                              &_item));
    }

    /**
     * @brief The box everything drawn is in.
     *
     * @return the box; one that holds nothing before the scene is finished.
     */
    D_NODISCARD
    ::dj_rect2d bounds() const D_NOEXCEPT
    {
        return ::d_scene2d_bounds(&raw());
    }

    /**
     * @brief How many items have a role.
     *
     * @param[in] _role  the role.
     * @return how many.
     */
    D_NODISCARD
    std::size_t count(
        const _Name& _role
    ) const D_NOEXCEPT
    {
        return ::d_scene2d_count(&raw(),
                                 DScene2DNames<_Name>::number(_role));
    }

    /**
     * @brief The first item that shows a thing.
     *
     * @param[in] _ref  the thing.
     * @return the item; `nullptr` where none does.
     */
    D_NODISCARD
    const item_type* find(
        const _Name& _ref
    ) const D_NOEXCEPT
    {
        return static_cast<const item_type*>(::d_scene2d_find(
            &raw(),
            DScene2DNames<_Name>::number(_ref)));
    }

    /**
     * @brief The frontmost item under a place, of those a pointer can pick.
     *
     * @param[in] _place  the place.
     * @return the item; `nullptr` where there is none.
     */
    D_NODISCARD
    const item_type* hit(
        const ::dj_point2d& _place
    ) const D_NOEXCEPT
    {
        return static_cast<const item_type*>(::d_scene2d_hit(&raw(),
                                                             _place.x,
                                                             _place.y));
    }

private:
    /**
     * @brief A handle on an item that has been added.
     *
     * @param[in] _item  the item.
     * @return it.
     */
    ref_type made(
        const ::dj_scene2d_item* _item
    ) D_NOEXCEPT
    {
        return ref_type(raw(),
                        _item);
    }

    /**
     * @brief Adds a gradient.
     *
     * @param[in] _stops     its colours.
     * @param[in] _from      where it begins.
     * @param[in] _to        where it ends.
     * @param[in] _radius    how far out it goes.
     * @param[in] _radial    whether it goes out from a point.
     * @param[in] _in_space  whether the points are the space's the shape is in.
     * @return the paint.
     */
    paint_type gradient(
        std::initializer_list<stop_type> _stops,
        const ::dj_point2d&              _from,
        const ::dj_point2d&              _to,
        double                           _radius,
        bool                             _radial,
        bool                             _in_space
    )
    {
        ::dj_scene2d_gradient colors;  // filled before it is read

        colors.radial   = _radial;
        colors.in_space = _in_space;
        colors.first    = 0u;
        colors.count    = 0u;
        colors.from     = _from;
        colors.to       = _to;
        colors.radius   = _radius;

        return paint_type(::d_scene2d_gradient(
                                &raw(),
                                &colors,
                                _stops.begin(),
                                static_cast<re_std::uint32_t>(_stops.size())));
    }
};

// 4.3    By numbers
//------------------------------------------------------------------------------
// 4.3.1
// DScene2D, DScene2DPaint, DScene2DStop, DScene2DStroke, DScene2DItem,
// DScene2DRef, DScene2DGroup, DScene2DStep, DScene2DWalk
//   types: a scene whose things are named by numbers, and its parts.
typedef DBasicScene2D<DScene2DHolder, re_std::uint32_t> DScene2D;
typedef DBasicScene2DPaint<re_std::uint32_t>            DScene2DPaint;
typedef DBasicScene2DStop<re_std::uint32_t>             DScene2DStop;
typedef DBasicScene2DStroke<re_std::uint32_t>           DScene2DStroke;
typedef DBasicScene2DItem<re_std::uint32_t>             DScene2DItem;
typedef DBasicScene2DRef<re_std::uint32_t>              DScene2DRef;
typedef DBasicScene2DGroup<re_std::uint32_t>            DScene2DGroup;
typedef DBasicScene2DStep<re_std::uint32_t>             DScene2DStep;
typedef DBasicScene2DWalk<re_std::uint32_t>             DScene2DWalk;

static_assert(sizeof(DScene2D) == sizeof( ::dj_scene2d),
              "it is the C struct and adds nothing to it");
static_assert(sizeof(DScene2DPaint) == sizeof( ::dj_scene2d_paint),
              "it is the C struct and adds nothing to it");
static_assert(sizeof(DScene2DStop) == sizeof( ::dj_scene2d_stop),
              "it is the C struct and adds nothing to it");
static_assert(sizeof(DScene2DStroke) == sizeof( ::dj_scene2d_stroke),
              "it is the C struct and adds nothing to it");
static_assert(sizeof(DScene2DItem) == sizeof( ::dj_scene2d_item),
              "it is the C struct and adds nothing to it");
static_assert(sizeof(DScene2DRef) == sizeof( ::dj_scene2d_ref),
              "it is the C struct and adds nothing to it");
static_assert(sizeof(DScene2DGroup) == sizeof( ::dj_scene2d_ref),
              "it is the C struct and adds nothing to it");
static_assert(sizeof(DScene2DStep) == sizeof( ::dj_scene2d_walk),
              "it is the C struct and adds nothing to it");
static_assert(sizeof(DScene2DWalk) == sizeof( ::dj_scene2d_walk),
              "it is the C struct and adds nothing to it");
static_assert(sizeof(DScene2D::steps) == sizeof( ::dj_scene2d_walk),
              "it is the C struct and adds nothing to it");

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_SCENE2D_HPP
