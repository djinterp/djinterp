/*******************************************************************************
* djinterp [tools]                                                      json.hpp
*
* A small JSON value, reader and writer - enough for a sheet file.
*   Numbers are kept as the text they were read from, not as doubles: a
* sheet holds 64-bit values, and a double holds 53 bits of them. Objects keep
* their members in the order they were written, so a saved sheet reads the
* same way twice and a diff between two saves is a diff of what changed.
*   The reader takes RFC 8259 JSON. It is not a validator of the sheet: that
* is persist.hpp's job, on the value this produces.
*
* HOW TO USE
* ----------
*   parse_json reads text into a DJsonValue, or says where it stopped;
* write_json writes one back, its members in their order. set and push build a
* value member by member.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A number keeps its text
* and an object its members' order, as the description says.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 the file is empty rather
* than an error (D_ENV_LANG_IS_CPP17_OR_HIGHER), as every header of bitwisedom's
* is.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/tools/bitwisedom/json.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE VALUE
    ---------
    1.  DJsonValue
         1.  DJsonType
         2.  DJsonMember
         3.  DJsonValue
         4.  DJsonMember
2.  READING AND WRITING
    -------------------
    1.  parse_json
        write_json
*/

#ifndef DJINTERP_TOOLS_BITWISEDOM_JSON_HPP
#define DJINTERP_TOOLS_BITWISEDOM_JSON_HPP 1

// FLOOR: below C++17 this file is empty, rather than an error.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <string>       // std::string
#include <string_view>  // std::string_view
#include <vector>       // std::vector
// djinterp
#include "../../cpp/djinterp.hpp"  // framework root
// bitwisedom
#include "./bits.hpp"  // DU64, DI64


namespace bitwisedom
{


//==============================================================================
// 1.  THE VALUE
//==============================================================================

// 1.1    DJsonValue
//------------------------------------------------------------------------------
// 1.1.1
// DJsonType
//   enum: the six kinds of JSON value.
enum class DJsonType : int
{
    null = 0,
    boolean,
    number,
    string,
    array,
    object
};

// 1.1.2
// DJsonMember
//   struct: one member of an object, declared ahead so DJsonValue can hold
// a vector of them; defined below it.
struct DJsonMember;

// 1.1.3
// DJsonValue
//   struct: one JSON value. `text` is a string's contents or a number's
// spelling; `items` an array's elements; `members` an object's, in order.
struct DJsonValue
{
    DJsonType                type = DJsonType::null;
    bool                     flag = false;
    std::string              text;
    std::vector<DJsonValue>  items;
    std::vector<DJsonMember> members;

    /**
     * @brief Makes a boolean value.
     *
     * @param[in] _flag  the flag.
     * @return the value.
     */
    D_NODISCARD static
    DJsonValue boolean(
        bool _flag
    );

    /**
     * @brief Makes a number, written in decimal.
     *
     * @param[in] _number  the number.
     * @return the value.
     */
    D_NODISCARD static
    DJsonValue number(
        DI64 _number
    );

    /**
     * @brief Makes a number, written in six significant digits.
     *
     * @param[in] _number  the number.
     * @return the value.
     */
    D_NODISCARD static
    DJsonValue real(
        double _number
    );

    /**
     * @brief Makes a string value.
     *
     * @param[in] _text  the text.
     * @return the value.
     */
    D_NODISCARD static
    DJsonValue string(
        const std::string& _text
    );

    /**
     * @brief Makes an empty array.
     *
     * @return the value.
     */
    D_NODISCARD static
    DJsonValue array();

    /**
     * @brief Makes an empty object.
     *
     * @return the value.
     */
    D_NODISCARD static
    DJsonValue object();

    /**
     * @brief Finds an object's member.
     *
     * @param[in] _key  the member's key.
     * @return the member; nullptr for a missing key or a non-object.
     */
    D_NODISCARD
    const DJsonValue* find(
        const std::string& _key
    ) const;

    /**
     * @brief Sets an object's member: one put again keeps its place and takes
     *        the later value; a new one goes last.
     *
     * @param[in] _key    the member's key.
     * @param[in] _value  its value.
     */
    void set(
        const std::string& _key,
        DJsonValue         _value
    );

    /**
     * @brief Adds an item to an array, last.
     *
     * @param[in] _value  the item.
     */
    void push(
        DJsonValue _value
    );

    /**
     * @brief Reads a boolean.
     *
     * @param[in] _fallback  what any other kind reads as.
     * @return the flag, or the fallback.
     */
    D_NODISCARD
    bool as_bool(
        bool _fallback
    ) const;

    /**
     * @brief Reads a number as an integer.
     *
     * @param[in] _fallback  what any other kind, or a number that is no
     *                       integer, reads as.
     * @return the integer, or the fallback.
     */
    D_NODISCARD
    DI64 as_int(
        DI64 _fallback
    ) const;

    /**
     * @brief Reads a number as a real, with strtod.
     *
     * @param[in] _fallback  what any other kind reads as.
     * @return the real, or the fallback.
     */
    D_NODISCARD
    double as_real(
        double _fallback
    ) const;

    /**
     * @brief Reads a string's text.
     *
     * @param[in] _fallback  what any other kind reads as.
     * @return the text, or the fallback.
     */
    D_NODISCARD
    std::string as_string(
        const std::string& _fallback
    ) const;
};

// 1.1.4
// DJsonMember
//   struct: a member's name and its value.
struct DJsonMember
{
    std::string key;
    DJsonValue  value;
};


//==============================================================================
// 2.  READING AND WRITING
//==============================================================================

// 2.1    parse_json, write_json
//------------------------------------------------------------------------------
/**
 * @brief Reads one JSON value from text.
 *
 * @param[in]  _text   the text; blanks around the value are allowed,
 *                     anything else after it is an error.
 * @param[out] _value  the value read, when the text is JSON.
 * @param[out] _error  what is wrong, with its line and column, when not.
 * @return `true` if the text was one JSON value.
 */
D_NODISCARD
bool
parse_json(
    std::string_view _text,
    DJsonValue&      _value,
    std::string&     _error
);

/**
 * @brief Writes a JSON value as text.
 *
 * @param[in] _value  the value.
 * @return the text, ending in a newline: a scalar, or an array of scalars, on
 *         one line; an array or an object on one line where it fits in 80
 *         columns, and otherwise an item or a member to a line, indented four
 *         spaces a level.
 */
D_NODISCARD
std::string
write_json(
    const DJsonValue& _value
);

}  // namespace bitwisedom

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_TOOLS_BITWISEDOM_JSON_HPP
