/*******************************************************************************
* djinterp [tools]                                                     attrs.hpp
*
* Attribute records in one expression: attrs({ { "width", 0.5 }, ... }).
*   An option_value is a variant of bool, long, double and string, and a
* string literal handed to it would, at some library levels, choose bool.
* DAttrValue takes each kind of argument explicitly, so a literal is text, an
* int is a long and a float a double, whatever the library.
*
* HOW TO USE
* ----------
*   attrs({ { "width", 0.5 }, { "label", "Name" } }) gives an element's
* option set in one expression; each value is a DAttrValue, which keeps a
* string literal a string at every library level.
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
* path:      /inc/ui/bitwisedom/attrs.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef DJINTERP_UI_BITWISEDOM_ATTRS_HPP
#define DJINTERP_UI_BITWISEDOM_ATTRS_HPP 1

// std
#include <initializer_list>  // std::initializer_list
#include <string>            // std::string
#include <utility>           // std::pair
// uxoxo
#include <uxoxo/cpp/templates/element.hpp>  // option_set


namespace bitwisedom
{
namespace gui
{

// DAttrValue
//   struct: one attribute's value, converted the way it was meant.
struct DAttrValue
{
    ::djinterp::DOptionValue value;

    /**
     * @brief A flag's value.
     *
     * @param[in] _value  the flag.
     */
    DAttrValue(
        bool _value
    )
        : value(_value)
    {}

    /**
     * @brief A number's value, held as a long.
     *
     * @param[in] _value  the number.
     */
    DAttrValue(
        int _value
    )
        : value(static_cast<long>(_value))
    {}

    /**
     * @brief A number's value.
     *
     * @param[in] _value  the number.
     */
    DAttrValue(
        long _value
    )
        : value(_value)
    {}

    /**
     * @brief A real number's value.
     *
     * @param[in] _value  the number.
     */
    DAttrValue(
        double _value
    )
        : value(_value)
    {}

    /**
     * @brief A real number's value, held as a double.
     *
     * @param[in] _value  the number.
     */
    DAttrValue(
        float _value
    )
        : value(static_cast<double>(_value))
    {}

    /**
     * @brief A text's value, copied.
     *
     * @param[in] _value  the text: not nullptr.
     */
    DAttrValue(
        const char* _value
    )
        : value(std::string(_value))
    {}

    /**
     * @brief A text's value, copied.
     *
     * @param[in] _value  the text.
     */
    DAttrValue(
        const std::string& _value
    )
        : value(_value)
    {}
};

/**
 * @brief An attribute record from a list of names and values.
 *
 * @param[in] _entries  each attribute's name and value, in order; a name
 *                      given twice keeps its last value.
 * @return the record.
 */
inline
uxoxo::option_set
attrs(
    std::initializer_list<std::pair<const char*, DAttrValue>> _entries
)
{
    uxoxo::option_set made;

    for (const std::pair<const char*, DAttrValue>& each : _entries)
    {
        made.set(each.first,
                 each.second.value);
    }

    return made;
}

}  // namespace gui
}  // namespace bitwisedom


#endif  // DJINTERP_UI_BITWISEDOM_ATTRS_HPP
