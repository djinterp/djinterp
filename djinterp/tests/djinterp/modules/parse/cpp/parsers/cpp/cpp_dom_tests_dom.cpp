/*******************************************************************************
* djinterp [parse]                                         cpp_dom_tests_dom.cpp
*
*   The C++ document model: a small translation unit built by hand, then read by
* every accessor and every query.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/parse/cpp/parsers/cpp/cpp_dom_tests_dom.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

// std
#include <string>  // std::string
#include <vector>  // std::vector
// djinterp
#include "cpp_dom_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

namespace
{
    using ids_type = std::vector<DNodeId>;

    // DSample
    //   fixture: what `namespace shapes { template<typename T> class Shape :
    // public virtual Base {...}; int area(int w, int h); enum Hue { red }; }`
    // makes.
    struct DSample
    {
        DCppDom dom;
        DNodeId unit;
        DNodeId space;
        DNodeId shape;
        DNodeId constructor;
        DNodeId destructor;
        DNodeId draw;
        DNodeId side;
        DNodeId alias;
        DNodeId area;
        DNodeId hue;

        DSample()
            : dom()
        {
            unit  = dom.add_translation_unit("shapes.cpp");
            space = dom.add_namespace(unit, "shapes");
            shape = dom.add_class(space, "Shape");
            dom.add_template_param(shape, "T");
            dom.add_base_specifier(shape,
                                   "Base",
                                   access_specifier::public_,
                                   true);
            constructor = dom.add_constructor(shape);
            destructor  = dom.add_destructor(shape, qualifier::virtual_);
            draw        = dom.add_method(shape, "draw", "void");
            side        = dom.add_field(shape, "side", "double");
            alias       = dom.add_type_alias(shape, "value_type", "T");
            area        = dom.add_function(space, "area", "int");
            dom.add_parameter(area, "w", "int");
            dom.add_parameter(area, "h", "int");
            hue = dom.add_enum(space, "Hue");
            dom.add_enum_constant(hue, "red");
        }
    };
}

/*
tests_cpp_dom_names
  Tests the following:
  - each node's name, type, return type and underlying type read back as they
    were given
  - a constructor is named for its class, and a destructor with a tilde
  - a node with no qualified name gives its own
*/
bool
tests_cpp_dom_names()
{
    DSample  s;
    DCppDom& dom = s.dom;

    if ( (dom.name_of(s.unit) != "shapes.cpp")     ||
         (dom.name_of(s.constructor) != "Shape")   ||
         (dom.name_of(s.destructor) != "~Shape")   ||
         (dom.type_of(s.side) != "double")         ||
         (dom.return_type_of(s.area) != "int")     ||
         (dom.underlying_type_of(s.alias) != "T")  ||
         (dom.qualified_name_of(s.draw) != "draw") )
    {
        return false;
    }

    dom.set_qualified_name(s.draw, "shapes::Shape::draw");
    dom.set_signature(s.draw, "void ()");

    return ( (dom.qualified_name_of(s.draw) == "shapes::Shape::draw")  &&
             (dom.signature_of(s.draw) == "void ()")                   &&
             (dom.find_by_qualified_name("shapes::Shape::draw") ==
              s.draw)                                                  &&
             (dom.find_by_qualified_name("draw") == null_node) );
}

/*
tests_cpp_dom_annotations
  Tests the following:
  - a location, a comment, qualifiers, a stable id and a definition mark set on
    a node are the ones it then has, and no other node's
*/
bool
tests_cpp_dom_annotations()
{
    DSample  s;
    DCppDom& dom = s.dom;

    dom.set_location(s.draw, "shapes.hpp", 12u, 5u);
    dom.set_comment(s.draw, "draws it");
    dom.set_qualifiers(s.draw, qualifier::virtual_);
    dom.add_qualifier(s.draw, qualifier::const_);
    dom.set_stable_id(s.draw, 77u);
    dom.mark_definition(s.draw);
    dom.mark_deleted(s.constructor);
    dom.mark_deprecated(s.area);

    const DCppDomNode& draw = dom.payload(s.draw);

    return ( (dom.resolve(draw.m_file) == "shapes.hpp")   &&
             (draw.m_line == 12u)                         &&
             (draw.m_column == 5u)                        &&
             (dom.comment_of(s.draw) == "draws it")       &&
             (dom.comment_of(s.area).empty())             &&
             (draw.m_qualifiers ==
              (qualifier::virtual_ | qualifier::const_))  &&
             (draw.m_is_definition)                       &&
             (!dom.payload(s.area).m_is_definition)       &&
             (dom.find_by_stable_id(77u) == s.draw)       &&
             (dom.find_by_stable_id(78u) == null_node)    &&
             ((dom.payload(s.constructor).m_qualifiers &
               qualifier::deleted_) != 0u)                &&
             ((dom.payload(s.area).m_qualifiers &
               qualifier::deprecated_) != 0u) );
}

/*
tests_cpp_dom_queries
  Tests the following:
  - each query gives the nodes of its kind, in order, and no others
  - a name nothing has, and one that only a type has, find nothing
  - the counts a class and a function keep of what was added to them
*/
bool
tests_cpp_dom_queries()
{
    DSample        s;
    const DCppDom& dom = s.dom;

    if ( (dom.namespaces() != ids_type{ s.space })         ||
         (dom.classes() != ids_type{ s.shape })            ||
         (dom.functions() != ids_type{ s.area })           ||
         (dom.fields(s.shape) != ids_type{ s.side })       ||
         (dom.parameters(s.area).size() != 2u)             ||
         (dom.template_params(s.shape).size() != 1u)       ||
         (dom.base_specifiers(s.shape).size() != 1u)       ||
         (dom.enum_constants(s.hue).size() != 1u)          ||
         (dom.members(s.shape).size() != 5u)               ||
         (dom.find_by_name("Shape") !=
          (ids_type{ s.shape, s.constructor }))            ||
         (dom.find_by_name("side") != ids_type{ s.side })  ||
         (!dom.find_by_name("double").empty())             ||
         (!dom.find_by_name("nothing").empty()) )
    {
        return false;
    }

    const ids_type methods = dom.methods(s.shape);
    bool           found   = false;

    for (DNodeId id : methods)
    {
        found = found || (id == s.draw);
    }

    return ( (found)                                              &&
             (dom.payload(s.shape).m_member_count == 5u)          &&
             (dom.payload(s.shape).m_base_count == 1u)            &&
             (dom.payload(s.shape).m_template_param_count == 1u)  &&
             (dom.payload(s.area).m_param_count == 2u)            &&
             ((dom.payload(s.shape).m_qualifiers &
               qualifier::template_) != 0u) );
}

/*
tests_cpp_dom_empty
  Tests the following:
  - every query of a model with nothing in it finds nothing, and one that is
    cleared can be built again
*/
bool
tests_cpp_dom_empty()
{
    DSample s;

    s.dom.clear();

    if ( (!s.dom.classes().empty())              ||
         (!s.dom.callables().empty())            ||
         (!s.dom.find_by_name("Shape").empty())  ||
         (s.dom.find_by_stable_id(0u) != null_node) )
    {
        return false;
    }

    const DNodeId unit = s.dom.add_translation_unit("again.cpp");

    return (s.dom.name_of(unit) == "again.cpp");
}

NS_END  // testing
NS_END  // djinterp
