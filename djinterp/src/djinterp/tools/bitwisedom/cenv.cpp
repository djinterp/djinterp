/*******************************************************************************
* djinterp [tools]                                                      cenv.cpp
*
* The define environment: the standard headers' macros, the expander, the
* evaluator, the directive walker and the suggestions.
*   The expander keeps its work as a stack, the next token on top, so that
* a replacement goes back on top to be rescanned together with the tokens
* after it, as the standard says; arguments are expanded on their own, as
* though they were the rest of the file. Hide sets are sorted vectors of
* macro ids, and invocations are records the tokens point into.
*   The evaluator is a recursive descent over the expanded tokens, one
* function per precedence level. It never stops at a problem it can carry:
* undefined behaviour marks the operand and is reported once, where it
* arose; only an error - a name nothing defines, a string, a syntax
* error - ends the evaluation.
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/tools/bitwisedom/cenv.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.09
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/tools/bitwisedom/cenv.hpp"  // corresponding header

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <algorithm>    // std::sort, std::find, std::min, std::max
#include <cctype>       // std::isupper, std::isdigit, std::isspace
#include <cstddef>      // std::size_t
#include <functional>   // std::function
#include <iterator>     // std::back_inserter
#include <map>          // std::map
#include <set>          // std::set
#include <string>       // std::string, std::to_string
#include <string_view>  // std::string_view
#include <utility>      // std::move
#include <vector>       // std::vector


namespace bitwisedom
{

namespace
{


//==============================================================================
// 1.  TYPES
//==============================================================================

// RANK_*
//   constants: the standard integer types' ranks.
const int RANK_BOOL  = 0;
const int RANK_CHAR  = 1;
const int RANK_SHORT = 2;
const int RANK_INT   = 3;
const int RANK_LONG  = 4;
const int RANK_LLONG = 5;

// STEP_LIMIT / DEPTH_LIMIT
//   constants: how many tokens an expansion may handle, and how deeply an
// expression may nest, before the text is refused as too large.
const long STEP_LIMIT  = 2000000;
const int  DEPTH_LIMIT = 400;

/**
 * @brief Says how many bits long has in a data model: 64 in LP64 only.
 *
 * @param[in] _model  the data model.
 * @return the bits.
 *
 * long is 64 bits in LP64 only; LLP64 and ILP32 keep it at 32.
 */
int
long_bits(
    DDataModel _model
)
{
    return (_model == DDataModel::lp64) ? 64 : 32;
}

/**
 * @brief Says how many bits a rank has in a data model.
 *
 * @param[in] _rank   the rank.
 * @param[in] _model  the data model.
 * @return the bits.
 *
 * Each rank's bits; long by the data model, long long 64.
 */
int
rank_bits(
    int        _rank,
    DDataModel _model
)
{
    // each rank's bits
    switch (_rank)
    {
        case RANK_BOOL:  return 8;
        case RANK_CHAR:  return 8;
        case RANK_SHORT: return 16;
        case RANK_INT:   return 32;
        case RANK_LONG:  return long_bits(_model);
        default:         break;
    }

    return 64;
}

/**
 * @brief Names a rank, signed or not.
 *
 * @param[in] _rank    the rank.
 * @param[in] _signed  whether it is signed.
 * @param[in] _level   the language level.
 * @return the name.
 *
 * Each rank's name, signed or not; bool is C23's and C++'s spelling, _Bool the
 * older C's.
 */
std::string
rank_name(
    int       _rank,
    bool      _signed,
    DStandard _level
)
{
    // each rank's name
    switch (_rank)
    {
        case RANK_BOOL:
            return ( (cpp_level(_level)) ||
                     (_level == DStandard::c23) ) ? "bool" : "_Bool";

        case RANK_CHAR:
            return _signed ? "signed char" : "unsigned char";

        case RANK_SHORT:
            return _signed ? "short" : "unsigned short";

        case RANK_INT:
            return _signed ? "int" : "unsigned int";

        case RANK_LONG:
            return _signed ? "long" : "unsigned long";

        default:
            break;
    }

    return _signed ? "long long" : "unsigned long long";
}

/**
 * @brief Makes a rank's type.
 *
 * @param[in] _rank      the rank.
 * @param[in] _signed    whether it is signed.
 * @param[in] _settings  the environment's settings.
 * @param[in] _name      its name; empty for the rank's own.
 * @return the type: its bits by the data model, its name its own unless one is
 *         given.
 *
 * A rank's type: its bits by the data model, its name its own unless one is
 * given - a typedef's, say. bool is never signed.
 */
DCType
make_type(
    int                _rank,
    bool               _signed,
    const DCSettings&  _settings,
    const std::string& _name = std::string()
)
{
    DCType made;
    made.rank      = _rank;
    made.is_signed = ( (_rank != RANK_BOOL) &&
                       (_signed) );
    made.bits      = rank_bits(_rank,
                               _settings.model);
    made.name      = _name.empty() ? rank_name(_rank,
                                               made.is_signed,
                                               _settings.level)
                                   : _name;

    return made;
}

/**
 * @brief Makes a mask of the low bits of a width.
 *
 * @param[in] _bits  the width.
 * @return the mask.
 *
 * the low _bits bits.
 */
DU64
mask_of(
    int _bits
)
{
    return (_bits >= 64) ? ~DU64(0)
                         : ((DU64(1) << _bits) - 1u);
}

/**
 * @brief Says the largest value a type holds.
 *
 * @param[in] _type  the type.
 * @return the value.
 *
 * A bool's is 1; a signed type's half its range, an unsigned type's all ones.
 */
DU64
type_max(
    const DCType& _type
)
{
    // bool: 1
    if (_type.rank == RANK_BOOL)
    {
        return 1;
    }

    return _type.is_signed ? (mask_of(_type.bits) >> 1)
                           : mask_of(_type.bits);
}

/**
 * @brief Says the smallest value a type holds.
 *
 * @param[in] _type  the type.
 * @return the value.
 *
 * 0 for an unsigned type; else -(2^(bits-1)), without overflowing on the way.
 */
DI64
type_min(
    const DCType& _type
)
{
    // unsigned: 0
    if (!_type.is_signed)
    {
        return 0;
    }

    // -(2^(bits-1)), without overflowing on the way
    return -static_cast<DI64>(mask_of(_type.bits) >> 1) - 1;
}

/**
 * @brief Makes a value of a type from its bits.
 *
 * @param[in] _type  the type.
 * @param[in] _raw   the bits.
 * @return the value.
 *
 * a value of a type from its bits: cut to the width, and sign-extended when the
 * type is signed; a bool is 0 or 1.
 */
DCValue
make_value(
    const DCType& _type,
    DU64          _raw
)
{
    DCValue made;
    made.type = _type;

    // bool: 0 or 1
    if (_type.rank == RANK_BOOL)
    {
        made.bits = (_raw != 0) ? 1u : 0u;

        return made;
    }

    const DU64 mask = mask_of(_type.bits);
    DU64       bits = _raw & mask;

    // signed, narrower than 64 bits, with its top bit set: extended
    if ( (_type.is_signed)  &&
         (_type.bits < 64)  &&
         (((bits >> (_type.bits - 1)) & 1u) != 0) )
    {
        bits |= ~mask;
    }

    made.bits = bits;

    return made;
}

/**
 * @brief Writes a value as a number.
 *
 * @param[in] _value  the value.
 * @return the text.
 *
 * a value as a number: signed or unsigned as its type is.
 */
std::string
value_text(
    const DCValue& _value
)
{
    return _value.type.is_signed ? format_signed(_value.as_signed())
                                 : format_dec(_value.bits);
}

/**
 * @brief Whether a value is one a type can hold.
 *
 * @param[in] _value  the value.
 * @param[in] _type   the type.
 * @return `true` if the value is within the type's range.
 */
bool
fits(
    const DCValue& _value,
    const DCType&  _type
)
{
    // a signed value
    if (_value.type.is_signed)
    {
        const DI64 number = _value.as_signed();

        // negative: only a signed type can hold it
        if (number < 0)
        {
            return ( (_type.is_signed) &&
                     (number >= type_min(_type)) );
        }

        return (static_cast<DU64>(number) <= type_max(_type));
    }

    return (_value.bits <= type_max(_type));
}

/**
 * @brief Finds the type one of the standard typedef names stands for, by the
 *        data model: <stdint.h>'s, <stddef.h>'s, and the character types C
 *        makes typedefs of and C++ keywords.
 *
 * @param[in]  _name      the name.
 * @param[in]  _settings  the level and the data model.
 * @param[out] _out       the type, named as the typedef is.
 * @return `true` if it is one of them.
 */
bool
typedef_type(
    const std::string& _name,
    const DCSettings&  _settings,
    DCType&            _out
)
{
    struct entry
    {
        const char* name;
        int         rank;
        bool        is_signed;
    };

    const bool lp64  = (_settings.model == DDataModel::lp64);
    const bool llp64 = (_settings.model == DDataModel::llp64);
    const bool ilp32 = (_settings.model == DDataModel::ilp32);
    const int  wide  = lp64 ? RANK_LONG : RANK_LLONG;
    const int  ptr   = lp64 ? RANK_LONG : (ilp32 ? RANK_INT : RANK_LLONG);
    const int  fast  = lp64 ? RANK_LONG : RANK_INT;

    const entry table[] = {
        { "int8_t",         RANK_CHAR,  true  },
        { "uint8_t",        RANK_CHAR,  false },
        { "int16_t",        RANK_SHORT, true  },
        { "uint16_t",       RANK_SHORT, false },
        { "int32_t",        RANK_INT,   true  },
        { "uint32_t",       RANK_INT,   false },
        { "int64_t",        wide,       true  },
        { "uint64_t",       wide,       false },
        { "int_least8_t",   RANK_CHAR,  true  },
        { "uint_least8_t",  RANK_CHAR,  false },
        { "int_least16_t",  RANK_SHORT, true  },
        { "uint_least16_t", RANK_SHORT, false },
        { "int_least32_t",  RANK_INT,   true  },
        { "uint_least32_t", RANK_INT,   false },
        { "int_least64_t",  wide,       true  },
        { "uint_least64_t", wide,       false },
        { "int_fast8_t",    RANK_CHAR,  true  },
        { "uint_fast8_t",   RANK_CHAR,  false },
        { "int_fast16_t",   fast,       true  },
        { "uint_fast16_t",  fast,       false },
        { "int_fast32_t",   fast,       true  },
        { "uint_fast32_t",  fast,       false },
        { "int_fast64_t",   wide,       true  },
        { "uint_fast64_t",  wide,       false },
        { "intmax_t",       wide,       true  },
        { "uintmax_t",      wide,       false },
        { "intptr_t",       ptr,        true  },
        { "uintptr_t",      ptr,        false },
        { "ptrdiff_t",      ptr,        true  },
        { "size_t",         ptr,        false },
        { "ssize_t",        ptr,        true  },
        { "wchar_t",        llp64 ? RANK_SHORT : RANK_INT, !llp64 },
        { "char8_t",        RANK_CHAR,  false },
        { "char16_t",       RANK_SHORT, false },
        { "char32_t",       RANK_INT,   false },
        { "_Bool",          RANK_BOOL,  false },
        { "bool",           RANK_BOOL,  false } };

    // each name
    for (const entry& each : table)
    {
        // this one
        if (_name == each.name)
        {
            _out = make_type(each.rank,
                             each.is_signed,
                             _settings,
                             _name);

            return true;
        }
    }

    return false;
}

/**
 * @brief Finds the common type of the usual arithmetic conversions, of operands
 *        already promoted.
 *
 * @param[in] _left      the left operand's type.
 * @param[in] _right     the right operand's type.
 * @param[in] _settings  the environment's settings.
 * @return the type.
 *
 * the usual arithmetic conversions' common type, of operands already promoted.
 * A result the same as an operand keeps that operand's name.
 */
DCType
usual(
    const DCType&     _left,
    const DCType&     _right,
    const DCSettings& _settings
)
{
    // the same type
    if (_left.same(_right))
    {
        return _left;
    }

    // both signed, or both unsigned: the higher rank
    if (_left.is_signed == _right.is_signed)
    {
        return (_left.rank >= _right.rank) ? _left : _right;
    }

    const DCType& unsigned_one = _left.is_signed ? _right : _left;
    const DCType& signed_one   = _left.is_signed ? _left : _right;

    // the unsigned one of no lower rank
    if (unsigned_one.rank >= signed_one.rank)
    {
        return unsigned_one;
    }

    // the signed type holds every value of the unsigned one
    if (signed_one.bits > unsigned_one.bits)
    {
        return signed_one;
    }

    return make_type(signed_one.rank,
                     false,
                     _settings);
}

/**
 * @brief Applies the integer promotions to a type.
 *
 * @param[in] _type      the type.
 * @param[in] _settings  the environment's settings.
 * @return the type promoted.
 *
 * the integer promotions: anything of lower rank than int becomes int, which
 * holds every value of every narrower type here.
 */
DCType
promoted(
    const DCType&     _type,
    const DCSettings& _settings
)
{
    // lower than int
    if (_type.rank < RANK_INT)
    {
        return make_type(RANK_INT,
                         true,
                         _settings);
    }

    return _type;
}

/**
 * @brief Finds the type C gives an integer literal.
 *
 * @param[in]  _literal   the literal, decoded.
 * @param[in]  _settings  the level and the data model.
 * @param[out] _out       its type.
 * @param[out] _problem   what is wrong, when something is; may be set on
 *                        success.
 * @return `true` for a type, with `_problem` set for a decimal too big for
 *         every signed type; `false` for a _BitInt literal.
 *
 * The first type of its list that holds its value. The list depends on the
 * suffix and on whether it is written in decimal, which only ever looks for
 * signed types.
 */
bool
literal_type(
    const DCLiteral&  _literal,
    const DCSettings& _settings,
    DCType&           _out,
    std::string&      _problem
)
{
    std::vector<std::pair<int, bool>> list;
    const bool                        decimal = (_literal.base == 10);

    // _BitInt
    if (_literal.bit_precise)
    {
        _problem = "a _BitInt literal (wb) is not evaluated here";

        return false;
    }

    // z: the pointer-sized type
    if (_literal.size)
    {
        const int ptr = (_settings.model == DDataModel::lp64)  ? RANK_LONG
                      : (_settings.model == DDataModel::ilp32) ? RANK_INT
                                                               : RANK_LLONG;

        list.emplace_back(ptr,
                          !_literal.is_unsigned);
    }
    else if (_literal.is_unsigned)
    {
        // unsigned: each unsigned type from its suffix's
        for (int rank = RANK_INT + _literal.longs; rank <= RANK_LLONG; ++rank)
        {
            list.emplace_back(rank,
                              false);
        }
    }
    else
    {
        // signed: each type from its suffix's
        for (int rank = RANK_INT + _literal.longs; rank <= RANK_LLONG; ++rank)
        {
            list.emplace_back(rank,
                              true);

            // hex, octal and binary try the unsigned one too
            if (!decimal)
            {
                list.emplace_back(rank,
                                  false);
            }
        }
    }

    // each type of the list
    for (const std::pair<int, bool>& each : list)
    {
        const DCType candidate = make_type(each.first,
                                           each.second,
                                           _settings);

        // the first that holds it
        if (_literal.value <= type_max(candidate))
        {
            _out = candidate;

            return true;
        }
    }

    // a decimal too large for every signed type: the compilers make it
    // unsigned, and say so
    _out     = make_type(RANK_LLONG,
                         false,
                         _settings);
    _problem = "is too large for every signed type; it is taken as "
               "unsigned long long";

    return true;
}

/**
 * @brief Whether a name is one the implementation keeps.
 *
 * @param[in] _name  the name.
 * @return `true` for an underscore and a capital, or two underscores, at the
 *         start.
 */
bool
is_reserved_name(
    const std::string& _name
)
{
    return ( (_name.size() >= 2)  &&
             (_name[0] == '_')    &&
             ( (_name[1] == '_') ||
               (std::isupper(static_cast<unsigned char>(_name[1]))) ) );
}

/**
 * @brief Whether a name is written as macros are.
 *
 * @param[in] _name  the name.
 * @return `true` for capitals, digits and underscores, with at least two
 *         letters.
 */
bool
looks_like_macro(
    const std::string& _name
)
{
    int letters = 0;

    // each character
    for (char each : _name)
    {
        const unsigned char c = static_cast<unsigned char>(each);

        // a capital
        if (std::isupper(c))
        {
            ++letters;
        }
        else if ( (!std::isdigit(c)) &&
                  (each != '_') )
        {
            return false;
        }
    }

    return (letters >= 2);
}


//==============================================================================
// 2.  THE STANDARD HEADERS
//==============================================================================

/**
 * @brief Writes what the standard headers and the compiler define, as #define
 *        lines.
 *
 * @param[in] _settings  the environment's settings.
 * @return the lines.
 *
 * What the standard headers and the compiler define, as #define lines: the data
 * model decides the 64-bit types' suffixes and the pointer-sized types, and the
 * language and level decide <stdbool.h> and the version macros.
 *
 * Long on purpose: it is a table, one #define line for each macro the standard
 * headers and the compiler give, by data model, language and level.
 */
std::string
standard_text(
    const DCSettings& _settings
)
{
    const bool        lp64     = (_settings.model == DDataModel::lp64);
    const bool        llp64    = (_settings.model == DDataModel::llp64);
    const bool        ilp32    = (_settings.model == DDataModel::ilp32);
    const bool        cpp      = cpp_level(_settings.level);
    const char* const l64      = lp64 ? "L" : "LL";
    const std::string s64      = l64;
    const std::string ptr_max  = lp64  ? "9223372036854775807L"
                               : ilp32 ? "2147483647"
                                       : "9223372036854775807LL";
    const std::string ptr_umax = lp64  ? "0xFFFFFFFFFFFFFFFFUL"
                               : ilp32 ? "0xFFFFFFFFU"
                                       : "0xFFFFFFFFFFFFFFFFULL";
    std::string       out;

    // define: one line of the text
    auto define = [&out](const std::string& _line)
    {
        out += "#define " + _line + "\n";
    };

    // <stdint.h>
    define("INT8_MIN (-127 - 1)");
    define("INT8_MAX 127");
    define("UINT8_MAX 255");
    define("INT16_MIN (-32767 - 1)");
    define("INT16_MAX 32767");
    define("UINT16_MAX 65535");
    define("INT32_MIN (-2147483647 - 1)");
    define("INT32_MAX 2147483647");
    define("UINT32_MAX 0xFFFFFFFFU");
    define("INT64_MIN (-9223372036854775807" + s64 + " - 1)");
    define("INT64_MAX 9223372036854775807" + s64);
    define("UINT64_MAX 0xFFFFFFFFFFFFFFFFU" + s64);

    // each width's least types
    for (const char* bits : { "8", "16", "32", "64" })
    {
        const std::string n = bits;

        define("INT_LEAST" + n + "_MIN INT" + n + "_MIN");
        define("INT_LEAST" + n + "_MAX INT" + n + "_MAX");
        define("UINT_LEAST" + n + "_MAX UINT" + n + "_MAX");
    }

    define("INT8_C(c) c");
    define("INT16_C(c) c");
    define("INT32_C(c) c");
    define("INT64_C(c) c ## " + s64);
    define("UINT8_C(c) c");
    define("UINT16_C(c) c");
    define("UINT32_C(c) c ## U");
    define("UINT64_C(c) c ## U" + s64);
    define("INTMAX_C(c) c ## " + s64);
    define("UINTMAX_C(c) c ## U" + s64);
    define("INTMAX_MIN INT64_MIN");
    define("INTMAX_MAX INT64_MAX");
    define("UINTMAX_MAX UINT64_MAX");
    define("INTPTR_MIN (-" + ptr_max + " - 1)");
    define("INTPTR_MAX " + ptr_max);
    define("UINTPTR_MAX " + ptr_umax);
    define("PTRDIFF_MIN INTPTR_MIN");
    define("PTRDIFF_MAX INTPTR_MAX");
    define("SIZE_MAX UINTPTR_MAX");
    define(llp64 ? "WCHAR_MIN 0x0000" : "WCHAR_MIN (-2147483647 - 1)");
    define(llp64 ? "WCHAR_MAX 0xFFFF" : "WCHAR_MAX 2147483647");

    // <limits.h>
    define("CHAR_BIT 8");
    define("SCHAR_MIN (-128)");
    define("SCHAR_MAX 127");
    define("UCHAR_MAX 255");
    define("CHAR_MIN SCHAR_MIN");
    define("CHAR_MAX SCHAR_MAX");
    define("SHRT_MIN (-32768)");
    define("SHRT_MAX 32767");
    define("USHRT_MAX 65535");
    define("INT_MIN (-2147483647 - 1)");
    define("INT_MAX 2147483647");
    define("UINT_MAX 0xFFFFFFFFU");
    define(lp64 ? "LONG_MAX 9223372036854775807L" : "LONG_MAX 2147483647L");
    define("LONG_MIN (-LONG_MAX - 1L)");
    define(lp64 ? "ULONG_MAX 0xFFFFFFFFFFFFFFFFUL" : "ULONG_MAX 0xFFFFFFFFUL");
    define("LLONG_MAX 9223372036854775807LL");
    define("LLONG_MIN (-LLONG_MAX - 1LL)");
    define("ULLONG_MAX 0xFFFFFFFFFFFFFFFFULL");

    // <stddef.h>, <stdbool.h> and the version, by language
    if (cpp)
    {
        const char* const version =
            (_settings.level == DStandard::cpp98) ? "199711L"
          : (_settings.level == DStandard::cpp11) ? "201103L"
          : (_settings.level == DStandard::cpp14) ? "201402L"
          : (_settings.level == DStandard::cpp17) ? "201703L"
          : (_settings.level == DStandard::cpp20) ? "202002L"
                                                 : "202302L";

        define("NULL 0");
        define(std::string("__cplusplus ") + version);
    }
    else
    {
        const char* const version =
            (_settings.level == DStandard::c99) ? "199901L"
          : (_settings.level == DStandard::c11) ? "201112L"
          : (_settings.level == DStandard::c17) ? "201710L"
                                               : "202311L";

        define("NULL ((void*)0)");
        define("__STDC__ 1");
        define(std::string("__STDC_VERSION__ ") + version);

        // <stdbool.h>'s, before C23 made them keywords
        if (_settings.level != DStandard::c23)
        {
            define("bool _Bool");
            define("true 1");
            define("false 0");
            define("__bool_true_false_are_defined 1");
        }
    }

    define("__STDC_HOSTED__ 1");

    // the data model's own names
    if (lp64)
    {
        define("__LP64__ 1");
        define("_LP64 1");
    }
    else if (llp64)
    {
        define("_WIN32 1");
        define("_WIN64 1");
    }
    else
    {
        define("__ILP32__ 1");
        define("_ILP32 1");
    }

    return out;
}


//==============================================================================
// 3.  EXPANSION
//==============================================================================

// DHideset
//   type: the macros a token may no longer be replaced by, as sorted ids.
using DHideset = std::vector<int>;

/**
 * @brief Unites two hide sets.
 *
 * @param[in] _a  one.
 * @param[in] _b  the other.
 * @return the union.
 *
 * The two sorted, merged.
 */
DHideset
hs_union(
    const DHideset& _a,
    const DHideset& _b
)
{
    DHideset out;

    std::set_union(_a.begin(),
                   _a.end(),
                   _b.begin(),
                   _b.end(),
                   std::back_inserter(out));

    return out;
}

/**
 * @brief Intersects two hide sets.
 *
 * @param[in] _a  one.
 * @param[in] _b  the other.
 * @return the intersection.
 *
 * The two sorted, intersected.
 */
DHideset
hs_intersect(
    const DHideset& _a,
    const DHideset& _b
)
{
    DHideset out;

    std::set_intersection(_a.begin(),
                          _a.end(),
                          _b.begin(),
                          _b.end(),
                          std::back_inserter(out));

    return out;
}

/**
 * @brief Whether a hide set holds a macro.
 *
 * @param[in] _set  the hide set, sorted.
 * @param[in] _id   the macro's id.
 * @return `true` if it holds it.
 */
bool
hs_has(
    const DHideset& _set,
    int             _id
)
{
    return std::binary_search(_set.begin(),
                              _set.end(),
                              _id);
}

// DXtok
//   struct: a token in expansion: the token, its hide set, and the
// invocation it came out of (-1: the text being evaluated).
struct DXtok
{
    DCToken  tok;
    DHideset hide;
    int      origin = -1;
};

// DInvocation
//   struct: one macro replaced, as it was written. `parent` is the
// invocation its name came out of; `line` and `column` where it stands in
// the evaluated text, or where its outermost ancestor does.
struct DInvocation
{
    std::string name;
    std::string text;
    int         parent = -1;
    int         line   = 0;
    int         column = 0;
};

/**
 * @brief Spells tokens, without the space the first one may lead with.
 *
 * @param[in] _tokens  the tokens.
 * @return the text.
 *
 * tokens spelled, without the space the first one may lead with.
 */
std::string
trimmed(
    const std::vector<DXtok>& _tokens
)
{
    std::string out;

    // each token
    for (const DXtok& each : _tokens)
    {
        // a placemarker: nothing
        if (each.tok.kind == DCClass::placemarker)
        {
            continue;
        }

        // a space before it, after the first
        if ( (!out.empty()) &&
             (each.tok.has(C_LEADING_SPACE)) )
        {
            out += ' ';
        }

        out += each.tok.text;
    }

    return out;
}

/**
 * @brief Gives a token, or takes from it, the space before it.
 *
 * @param[in,out] _token  the token.
 * @param[in]     _space  whether it has one.
 */
void
set_leading(
    DCToken& _token,
    bool     _space
)
{
    // with a space, or without
    if (_space)
    {
        _token.flags |= C_LEADING_SPACE;
    }
    else
    {
        _token.flags &= ~C_LEADING_SPACE;
    }

    return;
}

// DExpander
//   class: one expansion: the records of its invocations, and its
// diagnostics.
class DExpander
{
public:
    /**
     * @brief Makes an expander.
     *
     * @param[in]     _env          the environment.
     * @param[in]     _if_mode      whether this is an #if.
     * @param[in,out] _diagnostics  where diagnostics go.
     *
     * Keeps the environment, whether this is an #if, and where diagnostics go.
     */
    DExpander(
        const DCEnv&               _env,
        bool                       _if_mode,
        std::vector<DCDiagnostic>& _diagnostics
    )
        : m_env(_env),
          m_if_mode(_if_mode),
          m_diagnostics(_diagnostics)
    {}

    std::vector<DInvocation> records;
    std::vector<std::string> tested;  // names `defined` asked about

    /**
     * @brief Expands a token list through.
     *
     * @param[in] _tokens  the tokens.
     * @return the tokens: every macro replaced, and the replacements rescanned
     *         with what follows them.
     *
     * a token list, expanded through: every macro replaced, and the
     * replacements rescanned with what follows them.
     *
     * Long on purpose: the expander's loop, a case for each thing a name can be
     * here; the cases share the work list, the output and the step count.
     */
    std::vector<DXtok> run(
        std::vector<DXtok> _tokens
    )
    {
        std::vector<DXtok> work(_tokens.rbegin(),
                                _tokens.rend());
        std::vector<DXtok> out;

        // token by token, the next on top
        while (!work.empty())
        {
            // past the step limit
            if (++m_steps > STEP_LIMIT)
            {
                // said once
                if (!m_overrun)
                {
                    m_overrun = true;
                    report(DCProblem::expansion,
                           "the expansion is too large to follow (a macro "
                           "that grows without end?)",
                           work.back());
                }

                // the rest as it is
                while (!work.empty())
                {
                    out.push_back(std::move(work.back()));
                    work.pop_back();
                }

                break;
            }

            DXtok current = std::move(work.back());
            work.pop_back();

            // not a name
            if (current.tok.kind != DCClass::identifier)
            {
                out.push_back(std::move(current));

                continue;
            }

            // an #if's own operator, answered
            if ( (m_if_mode) &&
                 (m_if_operator(current,
                                work,
                                out)) )
            {
                continue;
            }

            // __LINE__: the token's line
            if (current.tok.text == "__LINE__")
            {
                current.tok.kind = DCClass::number;
                current.tok.text =
                    std::to_string(std::max(1,
                                            current.tok.line));
                out.push_back(std::move(current));

                continue;
            }

            // __COUNTER__: the next number
            if (current.tok.text == "__COUNTER__")
            {
                current.tok.kind = DCClass::number;
                current.tok.text = std::to_string(m_counter++);
                out.push_back(std::move(current));

                continue;
            }

            const DCMacro* macro = m_env.find(current.tok.text);

            // no macro
            if (macro == nullptr)
            {
                out.push_back(std::move(current));

                continue;
            }

            const int id = m_id_of(macro->name);

            // a macro already being replaced here
            if (hs_has(current.hide,
                       id))
            {
                out.push_back(std::move(current));

                continue;
            }

            // object-like
            if (!macro->function_like)
            {
                // an object-like macro takes no arguments
                const std::vector<std::vector<DXtok>> no_args;

                const int      record = m_record_of(*macro,
                                                    current,
                                                    no_args);
                const DHideset hide   = hs_union(current.hide,
                                                 DHideset{ id });

                m_push_front(work,
                             m_substitute(*macro,
                                          no_args,
                                          hide,
                                          record,
                                          current.tok.flags));

                continue;
            }

            // a function-like macro's name is replaced only before a '('
            if ( (work.empty()) ||
                 (!work.back().tok.is("(")) )
            {
                out.push_back(std::move(current));

                continue;
            }

            std::vector<std::vector<DXtok>> args;
            std::vector<DXtok>              consumed;
            DXtok                           close;

            // arguments that never close
            if (!m_collect(*macro,
                           work,
                           args,
                           consumed,
                           close))
            {
                report(DCProblem::arguments,
                       "the arguments to " + macro->name + " never close",
                       current);
                out.push_back(std::move(current));
                out.insert(out.end(),
                           consumed.begin(),
                           consumed.end());

                continue;
            }

            std::string problem;

            // the wrong number of them
            if (!m_arity(*macro,
                         args,
                         problem))
            {
                report(DCProblem::arguments,
                       problem,
                       current);
                out.push_back(std::move(current));
                out.insert(out.end(),
                           consumed.begin(),
                           consumed.end());

                continue;
            }

            const int      record = m_record_of(*macro,
                                                current,
                                                args);
            const DHideset hide   = hs_union(hs_intersect(current.hide,
                                                          close.hide),
                                             DHideset{ id });

            m_push_front(work,
                         m_substitute(*macro,
                                      args,
                                      hide,
                                      record,
                                      current.tok.flags));
        }

        return out;
    }

    /**
     * @brief Lists the invocations a token came out of, innermost first.
     *
     * @param[in] _origin  the token's invocation record.
     * @return their names.
     */
    std::vector<std::string> chain_of(
        int _origin
    ) const
    {
        std::vector<std::string> chain;

        // each invocation, out to the text
        for (int at = _origin;
             at >= 0;
             at = records[static_cast<std::size_t>(at)].parent)
        {
            chain.push_back(records[static_cast<std::size_t>(at)].text);
        }

        return chain;
    }

    /**
     * @brief Says where a token stands in the evaluated text.
     *
     * @param[in]  _token   the token.
     * @param[out] _line    receives its line.
     * @param[out] _column  receives its column.
     *
     * where a token stands in the evaluated text: its own place, or its
     * outermost invocation's.
     */
    void place_of(
        const DXtok& _token,
        int&         _line,
        int&         _column
    ) const
    {
        // the text's own token
        if (_token.origin < 0)
        {
            _line   = _token.tok.line;
            _column = _token.tok.column;

            return;
        }

        const std::size_t  origin = static_cast<std::size_t>(_token.origin);
        const DInvocation& at     = records[origin];
        _line   = at.line;
        _column = at.column;

        return;
    }

    /**
     * @brief Says an error, with the chain of invocations the token came out of
     *        and its place in the evaluated text.
     *
     * @param[in] _problem  the problem.
     * @param[in] _message  the message.
     * @param[in] _where    the token it is about.
     */
    void report(
        DCProblem          _problem,
        const std::string& _message,
        const DXtok&       _where
    )
    {
        DCDiagnostic made;
        made.level   = DCLevel::error;
        made.problem = _problem;
        made.message = _message;
        made.chain   = chain_of(_where.origin);
        place_of(_where,
                 made.line,
                 made.column);
        m_diagnostics.push_back(std::move(made));

        return;
    }

private:
    /**
     * @brief Numbers a macro name, in the order first met, for hide sets.
     *
     * @param[in] _name  the name.
     * @return the number.
     *
     * Each macro name its number, in the order first met, for hide sets.
     */
    int m_id_of(
        const std::string& _name
    )
    {
        const auto found = m_ids.find(_name);

        // numbered already
        if (found != m_ids.end())
        {
            return found->second;
        }

        const int id = static_cast<int>(m_ids.size());
        m_ids[_name] = id;

        return id;
    }

    /**
     * @brief Puts tokens back on top of the work, first on top.
     *
     * @param[in,out] _work    the work list.
     * @param[in,out] _tokens  the tokens, moved.
     */
    static
    void m_push_front(
        std::vector<DXtok>&  _work,
        std::vector<DXtok>&& _tokens
    )
    {
        // each, the last first
        for (std::size_t i = _tokens.size(); i-- > 0; )
        {
            _work.push_back(std::move(_tokens[i]));
        }

        return;
    }

    /**
     * @brief Answers an #if's own operators: defined, and the __has_ operators.
     *
     * @param[in]     _current  the name just taken from the work.
     * @param[in,out] _work     the tokens still to be read, the next on top.
     * @param[in,out] _out      the tokens expanded so far.
     * @return `true` if the name was one of them, its answer put out; `false`
     *         for any other name.
     *
     * defined answers from the table without expanding its name, and the __has_
     * operators, which ask about things this environment has not seen, answer
     * 0.
     */
    bool m_if_operator(
        const DXtok&        _current,
        std::vector<DXtok>& _work,
        std::vector<DXtok>& _out
    )
    {
        const std::string& name = _current.tok.text;

        // defined
        if (name == "defined")
        {
            const bool paren = ( (!_work.empty()) &&
                                 (_work.back().tok.is("(")) );

            // in parentheses
            if (paren)
            {
                _work.pop_back();
            }

            // no name
            if ( (_work.empty()) ||
                 (_work.back().tok.kind != DCClass::identifier) )
            {
                report(DCProblem::syntax,
                       "'defined' needs a name",
                       _current);

                return true;
            }

            const std::string tested_name = _work.back().tok.text;
            _work.pop_back();

            // its closing parenthesis
            if (paren)
            {
                // there
                if ( (!_work.empty()) &&
                     (_work.back().tok.is(")")) )
                {
                    _work.pop_back();
                }
                else
                {
                    report(DCProblem::syntax,
                           "'defined(" + tested_name + "' is missing its ')'",
                           _current);
                }
            }

            tested.push_back(tested_name);

            DXtok answer = _current;
            answer.tok.kind = DCClass::number;
            answer.tok.text = (m_env.find(tested_name) != nullptr) ? "1" : "0";
            _out.push_back(std::move(answer));

            return true;
        }

        // not a __has_ operator with its parenthesis
        if ( (name.compare(0,
                           6,
                           "__has_") != 0)  ||
             (_work.empty())                ||
             (!_work.back().tok.is("(")) )
        {
            return false;
        }

        // __has_include(...) and its kin: the parenthesized operand, gone
        int depth = 0;

        // to the matching parenthesis
        while (!_work.empty())
        {
            const DXtok next = std::move(_work.back());
            _work.pop_back();

            depth += next.tok.is("(") ? 1 : 0;
            depth -= next.tok.is(")") ? 1 : 0;

            // closed
            if (depth == 0)
            {
                break;
            }
        }

        tested.push_back(name);

        DXtok answer = _current;
        answer.tok.kind = DCClass::number;
        answer.tok.text = "0";
        _out.push_back(std::move(answer));

        return true;
    }

    /**
     * @brief Collects a function-like macro's arguments.
     *
     * @param[in]     _macro     the macro.
     * @param[in,out] _work      the tokens to be read, a ( on top.
     * @param[out]    _args      the arguments.
     * @param[out]    _consumed  every token taken, to put back if they never
     *                           close.
     * @param[out]    _close     the closing parenthesis.
     * @return `true` if the arguments closed; `false` if the tokens ran out
     *         first.
     *
     * From the ( to its matching ): split at the commas outside nested
     * parentheses, except that a variadic macro's last argument takes the rest,
     * commas and all.
     */
    static
    bool m_collect(
        const DCMacro&                   _macro,
        std::vector<DXtok>&              _work,
        std::vector<std::vector<DXtok>>& _args,
        std::vector<DXtok>&              _consumed,
        DXtok&                           _close
    )
    {
        _consumed.push_back(std::move(_work.back()));
        _work.pop_back();

        std::vector<DXtok> current;
        int                depth = 0;

        // each token, to the closing parenthesis
        while (!_work.empty())
        {
            DXtok next = std::move(_work.back());
            _work.pop_back();
            _consumed.push_back(next);

            // a nested parenthesis
            if (next.tok.is("("))
            {
                ++depth;
            }
            else if (next.tok.is(")"))
            {
                // the closing one
                if (depth == 0)
                {
                    _args.push_back(std::move(current));
                    _close = std::move(next);

                    return true;
                }

                --depth;
            }
            else if ( (next.tok.is(","))  &&
                      (depth == 0)        &&
                      ( (!_macro.variadic) ||
                        (_args.size() < _macro.params.size()) ) )
            {
                _args.push_back(std::move(current));
                current.clear();

                continue;
            }

            current.push_back(std::move(next));
        }

        return false;
    }

    /**
     * @brief Whether the arguments are as many as a macro takes.
     *
     * @param[in]     _macro    the macro.
     * @param[in,out] _args     the arguments: F() made no arguments for a macro
     *                          of none, and an empty variadic part added when
     *                          it was left out.
     * @param[out]    _problem  what is wrong, when they are not.
     * @return `true` if they are; `false` with `_problem` set.
     */
    static
    bool m_arity(
        const DCMacro&                   _macro,
        std::vector<std::vector<DXtok>>& _args,
        std::string&                     _problem
    )
    {
        const std::size_t named = _macro.params.size();

        // F() is no arguments to a macro of none, and one empty argument
        // to a macro of one
        if ( (named == 0)         &&
             (!_macro.variadic)   &&
             (_args.size() == 1)  &&
             (_args[0].empty()) )
        {
            _args.clear();

            return true;
        }

        // variadic
        if (_macro.variadic)
        {
            // the variadic part may be left out altogether
            if (_args.size() == named)
            {
                _args.emplace_back();
            }

            // the named ones and the variadic part
            if (_args.size() == named + 1)
            {
                return true;
            }
        }
        else if (_args.size() == named)
        {
            return true;
        }

        const std::string count = format_dec(static_cast<DU64>(named));
        const std::string given = format_dec(static_cast<DU64>(_args.size()));

        _problem = "macro " + _macro.name + " takes " +
                   (_macro.variadic ? "at least " : "") + count +
                   ((named == 1) ? " argument" : " arguments") +
                   (named > 0 ? " (" + params_text(_macro) + ")" : "") +
                   ", and is given " + given;

        return false;
    }

    /**
     * @brief Records one invocation as it was written, its arguments spelled.
     *
     * @param[in] _macro  the macro.
     * @param[in] _name   the macro's name, as met.
     * @param[in] _args   the invocation's arguments, each a token list.
     * @return the record's index.
     *
     * One invocation recorded as it was written, its arguments spelled; its
     * place is the name's in the evaluated text, or, when the name came out of
     * another invocation, that one's.
     */
    int m_record_of(
        const DCMacro&                         _macro,
        const DXtok&                           _name,
        const std::vector<std::vector<DXtok>>& _args
    )
    {
        DInvocation made;
        made.name   = _macro.name;
        made.text   = _macro.name;
        made.parent = _name.origin;

        // function-like: its arguments
        if (_macro.function_like)
        {
            made.text += "(";

            // each argument
            for (std::size_t i = 0; i < _args.size(); ++i)
            {
                made.text += ((i == 0) ? "" : ", ") + trimmed(_args[i]);
            }

            made.text += ")";
        }

        // from the text itself
        if (_name.origin < 0)
        {
            made.line   = _name.tok.line;
            made.column = _name.tok.column;
        }
        else
        {
            const DInvocation& parent =
                records[static_cast<std::size_t>(_name.origin)];

            made.line   = parent.line;
            made.column = parent.column;
        }

        records.push_back(std::move(made));

        return static_cast<int>(records.size()) - 1;
    }

    /**
     * @brief Says which parameter a body token names.
     *
     * @param[in] _macro  the macro.
     * @param[in] _token  the body token.
     * @return the parameter's index, the variadic part the one past the named
     *         ones; -1 for none.
     *
     * which parameter a body token names, or -1; the variadic part is the one
     * past the named ones.
     */
    static
    int m_param_index(
        const DCMacro& _macro,
        const DCToken& _token
    )
    {
        // object-like, or not a name
        if ( (!_macro.function_like) ||
             (_token.kind != DCClass::identifier) )
        {
            return -1;
        }

        // each named parameter
        for (std::size_t i = 0; i < _macro.params.size(); ++i)
        {
            // this one
            if (_macro.params[i] == _token.text)
            {
                return static_cast<int>(i);
            }
        }

        // the variadic part's name
        if ( (_macro.variadic) &&
             (_token.text == _macro.variadic_name) )
        {
            return static_cast<int>(_macro.params.size());
        }

        return -1;
    }

    /**
     * @brief Applies `#` to an argument: its spelling as a string literal.
     *
     * @param[in] _arg     the argument.
     * @param[in] _hash    the `#` token.
     * @param[in] _record  the invocation's record.
     * @return the literal.
     *
     * `#` applied to an argument: its spelling as a string literal, the quotes
     * and backslashes of its literals escaped.
     */
    static
    DXtok m_stringized(
        const std::vector<DXtok>& _arg,
        const DCToken&            _hash,
        int                       _record
    )
    {
        std::string text  = "\"";
        bool        first = true;

        // each token
        for (const DXtok& each : _arg)
        {
            // a placemarker: nothing
            if (each.tok.kind == DCClass::placemarker)
            {
                continue;
            }

            // a space before it, after the first
            if ( (!first) &&
                 (each.tok.has(C_LEADING_SPACE)) )
            {
                text += ' ';
            }

            first = false;

            const bool quoted = ( (each.tok.kind == DCClass::string) ||
                                  (each.tok.kind == DCClass::character) );

            // each character
            for (char c : each.tok.text)
            {
                // a quote or a backslash inside a literal
                if ( (quoted) &&
                     ( (c == '"') ||
                       (c == '\\') ) )
                {
                    text += '\\';
                }

                text += c;
            }
        }

        text += "\"";

        DXtok made;
        made.tok      = _hash;
        made.tok.kind = DCClass::string;
        made.tok.text = std::move(text);
        made.origin   = _record;

        return made;
    }

    /**
     * @brief Applies `##`: the token before it and another become one, scanned
     *        again.
     *
     * @param[in,out] _out     the tokens the replacement goes to.
     * @param[in]     _right   the token after `##`.
     * @param[in]     _record  the invocation's record.
     *
     * `##`: the token before it and _right become one, scanned again. A
     * placemarker on the left gives way to the right; a result that is not
     * exactly one token is reported, and both are kept.
     */
    void m_paste(
        std::vector<DXtok>& _out,
        const DXtok&        _right,
        int                 _record
    )
    {
        DXtok& left = _out.back();

        // a placemarker on the left gives way to the right
        if (left.tok.kind == DCClass::placemarker)
        {
            const unsigned flags = left.tok.flags;
            left = _right;
            set_leading(left.tok,
                        (flags & C_LEADING_SPACE) != 0);

            return;
        }

        // a placemarker on the right changes nothing
        if (_right.tok.kind == DCClass::placemarker)
        {
            return;
        }

        const std::string joined = left.tok.text + _right.tok.text;
        const DCLexed     again  = lex_c(joined,
                                         m_env.settings().level,
                                         true);

        // not exactly one token
        if ( (again.tokens.size() != 1)                  ||
             (!again.errors.empty())                     ||
             (again.tokens[0].kind == DCClass::comment)  ||
             (again.tokens[0].text.size() != joined.size()) )
        {
            report(DCProblem::expansion,
                   "pasting \"" + left.tok.text + "\" and \"" +
                       _right.tok.text + "\" does not give one token",
                   _right.origin >= 0 ? _right : left);
            _out.push_back(_right);

            return;
        }

        left.tok.kind = again.tokens[0].kind;
        left.tok.text = joined;
        left.hide     = hs_intersect(left.hide,
                                     _right.hide);
        left.origin   = _record;

        return;
    }

    /**
     * @brief Gives a parameter's argument expanded, expanding it the first time
     *        it is wanted.
     *
     * @param[in]     _param     the parameter's index.
     * @param[in]     _args      the invocation's arguments, each a token list.
     * @param[in,out] _expanded  the arguments expanded so far.
     * @param[in,out] _done      which are.
     * @return the argument, expanded.
     *
     * Each argument is expanded once, the first time it is wanted, and kept.
     */
    std::vector<DXtok>& m_expansion_of(
        int                                    _param,
        const std::vector<std::vector<DXtok>>& _args,
        std::vector<std::vector<DXtok>>&       _expanded,
        std::vector<bool>&                     _done
    )
    {
        const std::size_t at = static_cast<std::size_t>(_param);

        // not expanded yet
        if (!_done[at])
        {
            _expanded[at] = run(_args[at]);
            _done[at]     = true;
        }

        return _expanded[at];
    }

    /**
     * @brief Makes a macro's replacement for one invocation.
     *
     * @param[in] _macro   the macro.
     * @param[in] _args    the invocation's arguments, each a token list.
     * @param[in] _hide    the invocation's hide set.
     * @param[in] _record  the invocation's record.
     * @param[in] _flags   the invocation's flags.
     * @return the replacement.
     *
     * A macro's replacement for one invocation: parameters replaced by their
     * arguments - expanded, except beside # and ## - # and ## and __VA_OPT__
     * applied, then every token given the invocation's hide set, and the first
     * the spacing the macro's name had.
     */
    std::vector<DXtok> m_substitute(
        const DCMacro&                         _macro,
        const std::vector<std::vector<DXtok>>& _args,
        const DHideset&                        _hide,
        int                                    _record,
        unsigned                               _flags
    )
    {
        std::vector<std::vector<DXtok>> expanded(_args.size());
        std::vector<bool>               done(_args.size(),
                                             false);
        std::vector<DXtok>              out;

        m_replace_range(_macro,
                        _args,
                        expanded,
                        done,
                        0,
                        _macro.tokens.size(),
                        _record,
                        out);

        out.erase(std::remove_if(out.begin(),
                                 out.end(),
                                 [](const DXtok& _each)
                                 {
                                     return (_each.tok.kind ==
                                             DCClass::placemarker);
                                 }),
                  out.end());

        // each token, given the invocation's hide set
        for (DXtok& each : out)
        {
            each.hide = hs_union(each.hide,
                                 _hide);
        }

        // the first takes the spacing the name had
        if (!out.empty())
        {
            set_leading(out.front().tok,
                        (_flags & C_LEADING_SPACE) != 0);
        }

        return out;
    }

    /**
     * @brief Pastes the operand after `##` to the token before it.
     *
     * @param[in]     _macro     the macro.
     * @param[in]     _args      the invocation's arguments, each a token list.
     * @param[in]     _next      the operand.
     * @param[in]     _variadic  the variadic part's index; -1 for none.
     * @param[in]     _record    the invocation's record.
     * @param[in,out] _out       the tokens the replacement goes to.
     *
     * The operand after ##, pasted to the token before it: a parameter's
     * argument unexpanded, its first token pasted and the rest following; an
     * empty argument pastes nothing, and `, ## __VA_ARGS__` with nothing drops
     * the comma. Any other token is pasted as it is.
     */
    void m_paste_operand(
        const DCMacro&                         _macro,
        const std::vector<std::vector<DXtok>>& _args,
        const DCToken&                         _next,
        int                                    _variadic,
        int                                    _record,
        std::vector<DXtok>&                    _out
    )
    {
        const int param = m_param_index(_macro,
                                        _next);

        // ## before a parameter
        if (param >= 0)
        {
            const std::vector<DXtok>& arg =
                _args[static_cast<std::size_t>(param)];

            // an empty argument
            if (arg.empty())
            {
                // `, ## __VA_ARGS__` with nothing drops the comma
                if ( (param == _variadic) &&
                     (_out.back().tok.is(",")) )
                {
                    _out.pop_back();
                }

                return;
            }

            m_paste(_out,
                    arg.front(),
                    _record);
            _out.insert(_out.end(),
                        arg.begin() + 1,
                        arg.end());

            return;
        }

        DXtok right;
        right.tok    = _next;
        right.origin = _record;
        m_paste(_out,
                right,
                _record);

        return;
    }

    /**
     * @brief Replaces __VA_OPT__ and its content.
     *
     * @param[in]     _macro     the macro.
     * @param[in]     _args      the invocation's arguments, each a token list.
     * @param[in,out] _expanded  the arguments expanded so far.
     * @param[in,out] _done      which are.
     * @param[in]     _at        __VA_OPT__'s index in the body.
     * @param[in]     _end       the body's end.
     * @param[in]     _record    the invocation's record.
     * @param[in,out] _out       the tokens the replacement goes to.
     * @return the closing parenthesis's index, where the replacement goes on
     *         from.
     *
     * __VA_OPT__ at _at, and its content to its closing parenthesis: replaced
     * as the rest of the body is, taking __VA_OPT__'s spacing, when the
     * variadic part expands to anything; else a placemarker. Gives the closing
     * parenthesis's index, where the replacement goes on from.
     */
    std::size_t m_va_opt(
        const DCMacro&                         _macro,
        const std::vector<std::vector<DXtok>>& _args,
        std::vector<std::vector<DXtok>>&       _expanded,
        std::vector<bool>&                     _done,
        std::size_t                            _at,
        std::size_t                            _end,
        int                                    _record,
        std::vector<DXtok>&                    _out
    )
    {
        const std::vector<DCToken>& body     = _macro.tokens;
        const DCToken&              each     = body[_at];
        const int                   variadic =
            static_cast<int>(_macro.params.size());

        std::size_t close = _at + 2;
        int         depth = 0;

        // to __VA_OPT__'s closing parenthesis
        for (; close < _end; ++close)
        {
            depth += body[close].is("(") ? 1 : 0;

            // a parenthesis closing
            if (body[close].is(")"))
            {
                // __VA_OPT__'s own
                if (depth == 0)
                {
                    break;
                }

                --depth;
            }
        }

        const bool present =
            !m_expansion_of(variadic,
                            _args,
                            _expanded,
                            _done).empty();

        // a variadic part with anything in it
        if (present)
        {
            const std::size_t first = _out.size();

            m_replace_range(_macro,
                            _args,
                            _expanded,
                            _done,
                            _at + 2,
                            close,
                            _record,
                            _out);

            // the content takes __VA_OPT__'s spacing
            if (first < _out.size())
            {
                set_leading(_out[first].tok,
                            each.has(C_LEADING_SPACE));
            }
        }
        else
        {
            DXtok mark;
            mark.tok.kind = DCClass::placemarker;
            mark.origin   = _record;
            _out.push_back(std::move(mark));
        }

        return close;
    }

    /**
     * @brief Puts a parameter's argument in its place.
     *
     * @param[in]     _args      the invocation's arguments, each a token list.
     * @param[in,out] _expanded  the arguments expanded so far.
     * @param[in,out] _done      which are.
     * @param[in]     _param     the parameter's index.
     * @param[in]     _pasted    whether it is beside `##`.
     * @param[in]     _each      the parameter's token in the body.
     * @param[in]     _record    the invocation's record.
     * @param[in,out] _out       the tokens the replacement goes to.
     *
     * A parameter's argument in its place: unexpanded before ##, else expanded,
     * and taking the parameter's spacing. An empty one leaves nothing, or
     * before ## a placemarker.
     */
    void m_argument(
        const std::vector<std::vector<DXtok>>& _args,
        std::vector<std::vector<DXtok>>&       _expanded,
        std::vector<bool>&                     _done,
        int                                    _param,
        bool                                   _pasted,
        const DCToken&                         _each,
        int                                    _record,
        std::vector<DXtok>&                    _out
    )
    {
        const std::vector<DXtok>& source =
            _pasted ? _args[static_cast<std::size_t>(_param)]
                    : m_expansion_of(_param,
                                     _args,
                                     _expanded,
                                     _done);

        // an empty argument
        if (source.empty())
        {
            // before ##: a placemarker
            if (_pasted)
            {
                DXtok mark;
                mark.tok.kind = DCClass::placemarker;
                mark.origin   = _record;
                _out.push_back(std::move(mark));
            }

            return;
        }

        const std::size_t first = _out.size();

        _out.insert(_out.end(),
                    source.begin(),
                    source.end());
        set_leading(_out[first].tok,
                    _each.has(C_LEADING_SPACE));

        return;
    }

    /**
     * @brief Replaces a range of a macro's body.
     *
     * @param[in]     _macro     the macro.
     * @param[in]     _args      the invocation's arguments, each a token list.
     * @param[in,out] _expanded  the arguments expanded so far.
     * @param[in,out] _done      which are.
     * @param[in]     _begin     the range's start.
     * @param[in]     _end       its end.
     * @param[in]     _record    the invocation's record.
     * @param[in,out] _out       the tokens the replacement goes to.
     *
     * The body from _begin to _end: # makes a string of a parameter's argument;
     * ## pastes the token before it to the next, an argument unexpanded, and `,
     * ## __VA_ARGS__` with no arguments drops the comma; __VA_OPT__'s content
     * is kept when the variadic part expands to anything, or leaves a
     * placemarker; any other parameter is its argument expanded - unexpanded
     * before ##. Every token made comes out of the invocation.
     */
    void m_replace_range(
        const DCMacro&                         _macro,
        const std::vector<std::vector<DXtok>>& _args,
        std::vector<std::vector<DXtok>>&       _expanded,
        std::vector<bool>&                     _done,
        std::size_t                            _begin,
        std::size_t                            _end,
        int                                    _record,
        std::vector<DXtok>&                    _out
    )
    {
        const std::vector<DCToken>& body     = _macro.tokens;
        const int                   variadic =
            _macro.variadic ? static_cast<int>(_macro.params.size()) : -1;

        // each token of the body
        for (std::size_t i = _begin; i < _end; ++i)
        {
            const DCToken& each = body[i];

            // # parameter
            if ( (_macro.function_like)  &&
                 (each.is("#"))          &&
                 (i + 1 < _end) )
            {
                const int param = m_param_index(_macro,
                                                body[i + 1]);

                // # before a parameter
                if (param >= 0)
                {
                    _out.push_back(m_stringized(
                                       _args[static_cast<std::size_t>(param)],
                                       each,
                                       _record));
                    ++i;

                    continue;
                }
            }

            // ## operand
            if ( (each.is("##"))  &&
                 (!_out.empty())  &&
                 (i + 1 < _end) )
            {
                m_paste_operand(_macro,
                                _args,
                                body[i + 1],
                                variadic,
                                _record,
                                _out);
                ++i;

                continue;
            }

            // __VA_OPT__ ( content )
            if ( (variadic >= 0)             &&
                 (each.named("__VA_OPT__"))  &&
                 (i + 1 < _end)              &&
                 (body[i + 1].is("(")) )
            {
                i = m_va_opt(_macro,
                             _args,
                             _expanded,
                             _done,
                             i,
                             _end,
                             _record,
                             _out);

                continue;
            }

            const int param = m_param_index(_macro,
                                            each);

            // not a parameter: as it is
            if (param < 0)
            {
                DXtok made;
                made.tok    = each;
                made.origin = _record;
                _out.push_back(std::move(made));

                continue;
            }

            const bool pasted = ( (i + 1 < _end) &&
                                  (body[i + 1].is("##")) );

            m_argument(_args,
                       _expanded,
                       _done,
                       param,
                       pasted,
                       each,
                       _record,
                       _out);
        }

        return;
    }

    const DCEnv&               m_env;
    bool                       m_if_mode;
    std::vector<DCDiagnostic>& m_diagnostics;
    std::map<std::string, int> m_ids;
    long                       m_steps   = 0;
    bool                       m_overrun = false;
    int                        m_counter = 0;
};

/**
 * @brief Says a name nothing defines, with the one or two names nearest it.
 *
 * @param[in] _name        the name.
 * @param[in] _candidates  the names defined.
 * @return the message.
 *
 * A name nothing defines, said with the one or two names nearest it.
 */
std::string
undefined_message(
    const std::string&              _name,
    const std::vector<std::string>& _candidates
)
{
    std::string                    message = _name + " is not defined";
    const std::vector<std::string> near    = suggest(_name,
                                                     _candidates);

    // one name near it, or two
    if (near.size() == 1)
    {
        message += "; did you mean " + near[0] + "?";
    }
    else if (near.size() > 1)
    {
        message += "; did you mean " + near[0] + " or " + near[1] + "?";
    }

    return message;
}


//==============================================================================
// 4.  EVALUATION
//==============================================================================

// DShiftRule
//   enum: what the language says of a signed left shift.
enum class DShiftRule
{
    strict,     // C, C++98: undefined unless the result is representable
    unsigned_,  // C++11 to C++17: representable as the unsigned type
    modular     // C++20 on: always defined, modulo 2^N
};

// DOperand
//   struct: a value being computed. `ub` means it met undefined behaviour
// and has no value; `cast` that its type was written in a cast.
struct DOperand
{
    DCValue value;
    bool    ub   = false;
    bool    cast = false;
};

// DEvaluator
//   class: one evaluation of an expanded token list.
class DEvaluator
{
public:
    /**
     * @brief Makes an evaluator.
     *
     * @param[in]     _settings  the environment's settings.
     * @param[in]     _scope     the scope.
     * @param[in]     _env       the environment.
     * @param[in]     _expander  the expander, for its records.
     * @param[in]     _if_mode   whether this is an #if.
     * @param[in,out] _result    the result to fill.
     *
     * Keeps the settings, the scope, the environment, the expander for its
     * records, whether this is an #if, and the result to fill; the shift rule
     * by the language and level: strict for C and C++98, unsigned-representable
     * for C++11 to C++17, modular from C++20.
     */
    DEvaluator(
        const DCSettings& _settings,
        const DCScope&    _scope,
        const DCEnv&      _env,
        const DExpander&  _expander,
        bool              _if_mode,
        DCResult&         _result
    )
        : m_settings(_settings),
          m_scope(_scope),
          m_env(_env),
          m_expander(_expander),
          m_if_mode(_if_mode),
          m_result(_result)
    {
        m_cpp  = cpp_level(_settings.level);
        m_rule = ( (!m_cpp) ||
                   (_settings.level == DStandard::cpp98) )
                     ? DShiftRule::strict
               : (_settings.level >= DStandard::cpp20) ? DShiftRule::modular
                                                      : DShiftRule::unsigned_;
    }

    /**
     * @brief Evaluates the tokens as one expression.
     *
     * @param[in] _tokens  the tokens, expanded.
     *
     * Every name looked up first, then one expression over all the tokens; one
     * left over is an error. Undefined behaviour leaves the result with no
     * value.
     */
    void run(
        const std::vector<DXtok>& _tokens
    )
    {
        m_tokens = &_tokens;

        // no tokens
        if (_tokens.empty())
        {
            m_fail(DCProblem::syntax,
                   "there is nothing to evaluate",
                   nullptr);

            return;
        }

        // a name with no value
        if (!m_names_known())
        {
            return;
        }

        const DOperand result = m_expression();

        // it failed
        if (m_failed)
        {
            return;
        }

        // tokens left after it
        if (m_at < _tokens.size())
        {
            m_fail(DCProblem::syntax,
                   "'" + _tokens[m_at].tok.text + "' after the expression",
                   &_tokens[m_at]);

            return;
        }

        m_result.value = result.value;

        // undefined behaviour: no value
        if (result.ub)
        {
            m_result.undefined_behaviour = true;

            return;
        }

        m_result.ok = true;

        return;
    }

private:
    // reporting

    /**
     * @brief Says a diagnostic, each once, by its text.
     *
     * @param[in] _level    its level.
     * @param[in] _problem  the problem.
     * @param[in] _message  the message.
     * @param[in] _where    the token it is about; nullptr for none.
     *
     * A diagnostic, with the chain and place of the token it is about; each
     * once, by its text.
     */
    void m_say(
        DCLevel            _level,
        DCProblem          _problem,
        const std::string& _message,
        const DXtok*       _where
    )
    {
        DCDiagnostic made;
        made.level   = _level;
        made.problem = _problem;
        made.message = _message;

        // a token to place it at
        if (_where != nullptr)
        {
            made.chain = m_expander.chain_of(_where->origin);
            m_expander.place_of(*_where,
                                made.line,
                                made.column);
        }

        // each once
        const std::string key = made.text();

        // said already
        if (!m_said.insert(key).second)
        {
            return;
        }

        m_result.diagnostics.push_back(std::move(made));

        return;
    }

    /**
     * @brief Says an error, stopping the evaluation.
     *
     * @param[in] _problem  the problem.
     * @param[in] _message  the message.
     * @param[in] _where    the token it is about; nullptr for none.
     *
     * The first error stops the evaluation; later ones are not said.
     */
    void m_fail(
        DCProblem          _problem,
        const std::string& _message,
        const DXtok*       _where
    )
    {
        // failed already
        if (m_failed)
        {
            return;
        }

        m_failed = true;
        m_say(DCLevel::error,
              _problem,
              _message,
              _where);

        return;
    }

    /**
     * @brief Notes undefined behaviour met, where the operand is evaluated.
     *
     * @param[in,out] _operand  the operand, left with no value.
     * @param[in]     _message  the message.
     * @param[in]     _where    the token it is about.
     */
    void m_undefined(
        DOperand&          _operand,
        const std::string& _message,
        const DXtok&       _where
    )
    {
        _operand.ub = true;

        // an operand being evaluated
        if (m_quiet == 0)
        {
            m_say(DCLevel::warning,
                  DCProblem::undefined,
                  _message,
                  &_where);
        }

        return;
    }

    /**
     * @brief Says a note, unless the operand is not being evaluated.
     *
     * @param[in] _problem  the problem.
     * @param[in] _message  the message.
     * @param[in] _where    the token it is about.
     */
    void m_noted(
        DCProblem          _problem,
        const std::string& _message,
        const DXtok&       _where
    )
    {
        // an operand being evaluated
        if (m_quiet == 0)
        {
            m_say(DCLevel::note,
                  _problem,
                  _message,
                  &_where);
        }

        return;
    }

    // tokens

    /**
     * @brief The token some way ahead.
     *
     * @param[in] _ahead  how far past the next.
     * @return the token, or `nullptr` past the end.
     */
    const DXtok* m_peek_token(
        std::size_t _ahead = 0
    ) const
    {
        const std::size_t at = m_at + _ahead;

        return (at < m_tokens->size()) ? &(*m_tokens)[at] : nullptr;
    }

    /**
     * @brief Whether the next token is an operator.
     *
     * @param[in] _spelling  the operator.
     * @return `true` if it is, C++'s alternative spellings included.
     */
    bool m_peek(
        const char* _spelling
    ) const
    {
        const DXtok* const next = m_peek_token();

        return ( (next != nullptr) &&
                 (m_punct(*next,
                          _spelling)) );
    }

    /**
     * @brief Whether a token is an operator, C++'s alternative spellings
     *        included.
     *
     * @param[in] _token     the token.
     * @param[in] _spelling  the operator.
     * @return `true` if it is spelled so, or, in C++, is the word for it.
     */
    bool m_punct(
        const DXtok& _token,
        const char*  _spelling
    ) const
    {
        // spelled so
        if (_token.tok.is(_spelling))
        {
            return true;
        }

        // C, or not a word
        if ( (!m_cpp) ||
             (_token.tok.kind != DCClass::identifier) )
        {
            return false;
        }

        const std::string& word = _token.tok.text;
        const std::string  want = _spelling;

        return ( ( (word == "and") &&
                   (want == "&&") )  ||
                 ( (word == "or") &&
                   (want == "||") )  ||
                 ( (word == "not") &&
                   (want == "!") )   ||
                 ( (word == "bitand") &&
                   (want == "&") )   ||
                 ( (word == "bitor") &&
                   (want == "|") )   ||
                 ( (word == "xor") &&
                   (want == "^") )   ||
                 ( (word == "compl") &&
                   (want == "~") )   ||
                 ( (word == "not_eq") &&
                   (want == "!=") ) );
    }

    /**
     * @brief Takes the next token.
     *
     * @return the token, or `nullptr` at the end.
     */
    const DXtok* m_next()
    {
        const DXtok* const at = m_peek_token();

        // not at the end
        if (at != nullptr)
        {
            ++m_at;
        }

        return at;
    }

    /**
     * @brief Takes an operator that must come next.
     *
     * @param[in] _spelling  the operator.
     * @return `true` if it was there; `false` with the evaluation failed.
     */
    bool m_expect(
        const char* _spelling
    )
    {
        // there
        if (m_peek(_spelling))
        {
            ++m_at;

            return true;
        }

        const DXtok* found = m_peek_token();

        m_fail(DCProblem::syntax,
               (found == nullptr)
                 ? std::string("the expression ends where '") + _spelling +
                       "' should be"
                 : std::string("'") + _spelling + "' expected, not '" +
                       found->tok.text + "'",
               (found != nullptr) ? found : m_last_token());

        return false;
    }

    /**
     * @brief The last token, for a diagnostic at the end.
     *
     * @return the token, or `nullptr` for no tokens.
     */
    const DXtok* m_last_token() const
    {
        return m_tokens->empty() ? nullptr : &m_tokens->back();
    }

    // names

    /**
     * @brief Whether a name is part of the language rather than something a
     *        definition must supply.
     *
     * @param[in] _name  the name.
     * @return `true` for a keyword of the level's language, or a standard
     *         typedef name.
     */
    bool m_word(
        const std::string& _name
    ) const
    {
        static const char* const words[]     = {
            "sizeof", "signed", "unsigned", "char", "short", "int", "long",
            "const", "volatile", "restrict", "void", "struct", "union",
            "enum", "_Alignof", "alignof", "_Bool", "__int64", "float",
            "double" };
        static const char* const cpp_words[] = {
            "static_cast", "reinterpret_cast", "const_cast", "dynamic_cast",
            "true", "false", "nullptr", "this", "std", "re_std", "and", "or",
            "not", "bitand", "bitor", "xor", "compl", "not_eq",
            "operator", "typename", "decltype" };

        DCType ignored;

        // each keyword
        for (const char* each : words)
        {
            // this one
            if (_name == each)
            {
                return true;
            }
        }

        // C++: its keywords too
        if (m_cpp)
        {
            // each
            for (const char* each : cpp_words)
            {
                // this one
                if (_name == each)
                {
                    return true;
                }
            }
        }

        // C23's
        if ( (m_c23()) &&
             ( (_name == "true")   ||
               (_name == "false")  ||
               (_name == "nullptr") ) )
        {
            return true;
        }

        return typedef_type(_name,
                            m_settings,
                            ignored);
    }

    /**
     * @brief Whether the level is C23.
     *
     * @return `true` if it is.
     */
    bool m_c23() const
    {
        return (m_settings.level == DStandard::c23);
    }

    /**
     * @brief Looks up every name the expansion left, before anything is
     *        computed.
     *
     * @return `true` if every name has a value; `false` with each that has none
     *         said, with what it might have meant.
     *
     * So all of the names nothing defines are reported together rather than the
     * first alone. In an #if, a name nothing defines is 0.
     */
    bool m_names_known()
    {
        std::vector<std::string>  unknown;
        std::vector<const DXtok*> where;

        // each token
        for (const DXtok& each : *m_tokens)
        {
            // not a name, a word of the language, or looked up already
            if ( (each.tok.kind != DCClass::identifier)  ||
                 (m_word(each.tok.text))                 ||
                 (m_known.count(each.tok.text) != 0) )
            {
                continue;
            }

            const std::string& name = each.tok.text;
            DCValue            value;
            std::string        error;

            // the scope has it
            if ( (!m_if_mode)      &&
                 (m_scope.lookup)  &&
                 (m_scope.lookup(name,
                                 value,
                                 error)) )
            {
                m_known[name] = value;

                continue;
            }

            // the scope refused it
            if (!error.empty())
            {
                m_fail(DCProblem::undefined_name,
                       error,
                       &each);

                return false;
            }

            // not listed yet
            if (std::find(unknown.begin(),
                          unknown.end(),
                          name) ==
                unknown.end())
            {
                unknown.push_back(name);
                where.push_back(&each);
            }
        }

        m_result.unknown = unknown;

        // every name has a value
        if (unknown.empty())
        {
            return true;
        }

        // an #if: each is 0
        if (m_if_mode)
        {
            // each name
            for (const std::string& name : unknown)
            {
                m_known[name] = make_value(m_int_type(),
                                           0);
            }

            return true;
        }

        std::vector<std::string> candidates = m_env.names();

        candidates.insert(candidates.end(),
                          m_scope.names.begin(),
                          m_scope.names.end());

        // each name nothing defines, said
        for (std::size_t i = 0; i < unknown.size(); ++i)
        {
            const std::string& name    = unknown[i];
            const std::string  message =
                (m_env.find(name) != nullptr)
                    ? name + " is defined in terms of itself, and is left as "
                      "a name"
                    : undefined_message(name,
                                        candidates);

            m_say(DCLevel::error,
                  DCProblem::undefined_name,
                  message,
                  where[i]);
        }

        m_failed = true;

        return false;
    }

    // types

    /**
     * @brief Says the type an integer constant starts at.
     *
     * @return int, or in an #if intmax_t.
     *
     * int, or in an #if intmax_t.
     */
    DCType m_int_type() const
    {
        return (m_if_mode) ? make_type(RANK_LLONG,
                                       true,
                                       m_settings,
                                       "intmax_t")
                           : make_type(RANK_INT,
                                       true,
                                       m_settings);
    }

    /**
     * @brief Says the type a truth has.
     *
     * @return bool in C++; int in C.
     *
     * bool in C++; int in C.
     */
    DCType m_truth_type() const
    {
        return m_cpp ? make_type(RANK_BOOL,
                                 false,
                                 m_settings)
                     : m_int_type();
    }

    /**
     * @brief Says size_t's type.
     *
     * @return the type, by the data model.
     *
     * size_t by the data model.
     */
    DCType m_size_type() const
    {
        DCType made;

        (void)typedef_type("size_t",
                           m_settings,
                           made);

        return made;
    }

    /**
     * @brief Widens a type, in an #if, to intmax_t or uintmax_t.
     *
     * @param[in] _type  the type.
     * @return the type.
     *
     * in an #if, every integer is intmax_t or uintmax_t.
     */
    DCType m_widened(
        const DCType& _type
    ) const
    {
        // not an #if
        if (!m_if_mode)
        {
            return _type;
        }

        return make_type(RANK_LLONG,
                         _type.is_signed,
                         m_settings,
                         _type.is_signed ? "intmax_t" : "uintmax_t");
    }

    /**
     * @brief Whether a token, and the ones after it, begin a type's name.
     *
     * @param[in] _ahead  how far past the next token it is.
     * @return `true` for a type keyword, C++'s ::, std:: or re_std:: before
     *         one, or a standard typedef name no definition has taken.
     */
    bool m_type_start(
        std::size_t _ahead
    ) const
    {
        const DXtok* first = m_peek_token(_ahead);

        // not a name
        if ( (first == nullptr) ||
             (first->tok.kind != DCClass::identifier) )
        {
            // C++'s ::uint32_t
            return ( (first != nullptr)     &&
                     (m_cpp)                &&
                     (first->tok.is("::"))  &&
                     (m_type_start(_ahead + 1)) );
        }

        const std::string& name = first->tok.text;
        DCType             ignored;

        static const char* const keywords[] = {
            "signed", "unsigned", "char", "short", "int", "long", "const",
            "volatile", "void", "_Bool", "struct", "union", "enum",
            "__int64", "float", "double" };

        // each type keyword
        for (const char* each : keywords)
        {
            // this one
            if (name == each)
            {
                return true;
            }
        }

        // std:: or re_std::
        if ( (m_cpp) &&
             ( (name == "std") ||
               (name == "re_std") ) )
        {
            const DXtok* scope = m_peek_token(_ahead + 1);

            return ( (scope != nullptr)     &&
                     (scope->tok.is("::"))  &&
                     (m_type_start(_ahead + 2)) );
        }

        return ( (m_known.count(name) == 0) &&
                 (typedef_type(name,
                               m_settings,
                               ignored)) );
    }

    /**
     * @brief Reads a type's name from the tokens on top.
     *
     * @param[out] _out      the type.
     * @param[out] _pointer  whether it is a pointer, or no integer at all.
     * @return `true` if a type was read; `false` with the evaluation failed.
     *
     * Specifiers in any order - signed, unsigned, char, short, int, long twice,
     * _Bool, and the qualifiers, which change nothing here - or one typedef
     * name, then any number of *, which make a pointer.
     *
     * Long on purpose: a parser of the specifier grammar, a case for each
     * specifier.
     */
    bool m_type_name(
        DCType& _out,
        bool&   _pointer
    )
    {
        int  longs       = 0;
        bool is_signed   = false;
        bool is_unsigned = false;
        int  base        = -1;       // a rank, or -1 for int's default
        bool any         = false;
        bool named       = false;
        bool other       = false;    // void, float, struct...

        _pointer = false;

        // each specifier
        for (;;)
        {
            const DXtok* at = m_peek_token();

            // the end
            if (at == nullptr)
            {
                break;
            }

            const std::string& name = at->tok.text;

            // not a word
            if (at->tok.kind != DCClass::identifier)
            {
                // C++'s leading ::
                if ( (m_cpp)             &&
                     (at->tok.is("::"))  &&
                     (!any) )
                {
                    ++m_at;

                    continue;
                }

                break;
            }

            // a qualifier: nothing here
            if ( (name == "const")     ||
                 (name == "volatile")  ||
                 (name == "restrict") )
            {
                ++m_at;

                continue;
            }

            // std:: or re_std::
            if ( (m_cpp) &&
                 ( (name == "std") ||
                   (name == "re_std") ) )
            {
                const DXtok* scope = m_peek_token(1);

                // followed by ::
                if ( (scope != nullptr) &&
                     (scope->tok.is("::")) )
                {
                    m_at += 2;

                    continue;
                }
            }

            // each specifier's part
            if (name == "signed")
            {
                is_signed = true;
            }
            else if (name == "unsigned")
            {
                is_unsigned = true;
            }
            else if (name == "char")
            {
                base = RANK_CHAR;
            }
            else if (name == "short")
            {
                base = RANK_SHORT;
            }
            else if (name == "int")
            {
                base = (base < 0) ? RANK_INT : base;
            }
            else if (name == "long")
            {
                ++longs;
            }
            else if (name == "__int64")
            {
                longs = 2;
            }
            else if (name == "_Bool")
            {
                base = RANK_BOOL;
            }
            else if ( (name == "void")    ||
                      (name == "float")   ||
                      (name == "double")  ||
                      (name == "struct")  ||
                      (name == "union")   ||
                      (name == "enum") )
            {
                other = true;
            }
            else if ( (!any) &&
                      (typedef_type(name,
                                    m_settings,
                                    _out)) )
            {
                named = true;
                ++m_at;
                any = true;

                break;
            }
            else if (other)
            {
                // a struct's tag
            }
            else
            {
                break;
            }

            ++m_at;
            any = true;
        }

        // each *: a pointer
        while (m_peek("*"))
        {
            ++m_at;
            _pointer = true;
        }

        // no type at all
        if (!any)
        {
            const DXtok* const at = m_peek_token();

            m_fail(DCProblem::syntax,
                   "a type was expected",
                   at);

            return false;
        }

        // not an integer
        if (other)
        {
            _pointer = true;   // not an integer, which is all that matters

            return true;
        }

        // a typedef name
        if (named)
        {
            return true;
        }

        // long three times
        if (longs > 2)
        {
            m_fail(DCProblem::syntax,
                   "'long long long' is too long",
                   m_peek_token());

            return false;
        }

        const int rank = (base == RANK_CHAR)  ? RANK_CHAR
                       : (base == RANK_SHORT) ? RANK_SHORT
                       : (base == RANK_BOOL)  ? RANK_BOOL
                       : (longs == 2)         ? RANK_LLONG
                       : (longs == 1)         ? RANK_LONG
                                              : RANK_INT;

        _out = make_type(rank,
                         !is_unsigned,
                         m_settings);

        // plain char is a type of its own, signed here
        if ( (rank == RANK_CHAR)  &&
             (!is_signed)         &&
             (!is_unsigned) )
        {
            _out.name = "char";
        }

        return true;
    }

    // conversions

    /**
     * @brief Converts an operand to a type.
     *
     * @param[in] _from   the operand.
     * @param[in] _to     the type.
     * @param[in] _where  the token it is about.
     * @param[in] _cast   whether a cast asked for it.
     * @return the operand converted.
     *
     * A value given a type. To a signed type that cannot hold it, the result is
     * implementation-defined in C and before C++20; every compiler here wraps
     * it, and that is noted.
     */
    DOperand m_converted(
        const DOperand& _from,
        const DCType&   _to,
        const DXtok&    _where,
        bool            _cast
    )
    {
        DOperand out;
        out.ub   = _from.ub;
        out.cast = _cast;

        // to a signed type that cannot hold it, before C++20
        if ( (_to.is_signed)  &&
             (!_from.ub)      &&
             (!fits(_from.value,
                    _to))     &&
             ( (!m_cpp) ||
               (m_settings.level < DStandard::cpp20) ) )
        {
            const DCValue wrapped = make_value(_to,
                                               _from.value.bits);

            m_noted(DCProblem::implementation,
                    value_text(_from.value) + " converted to " + _to.name +
                      " is implementation-defined; it wraps to " +
                      value_text(wrapped) + " here",
                    _where);
        }

        out.value = make_value(_to,
                               _from.value.bits);

        return out;
    }

    /**
     * @brief Promotes an operand.
     *
     * @param[in] _from  the operand.
     * @return the operand promoted.
     *
     * The integer promotions, then widened in an #if.
     */
    DOperand m_promote(
        const DOperand& _from
    )
    {
        DOperand out = _from;
        out.value = make_value(m_widened(promoted(_from.value.type,
                                                  m_settings)),
                               _from.value.bits);

        return out;
    }

    // the grammar

    /**
     * @brief Evaluates an expression: conditionals separated by commas.
     *
     * @return the last one's value.
     *
     * Conditionals separated by commas: the last one's value, undefined
     * behaviour from any. C notes the comma, which a constant expression may
     * not hold.
     */
    DOperand m_expression()
    {
        DOperand left = m_conditional();

        // each comma
        while ( (!m_failed) &&
                (m_peek(",")) )
        {
            const DXtok* const comma = m_next();

            // C
            if (!m_cpp)
            {
                m_noted(DCProblem::style,
                        "C does not allow the comma operator in a constant "
                        "expression",
                        *comma);
            }

            const DOperand right = m_conditional();
            const bool     ub    = left.ub;

            left    = right;
            left.ub = ( (ub) ||
                        (right.ub) );
        }

        return left;
    }

    /**
     * @brief Evaluates a conditional.
     *
     * @return the arm taken, converted to the arms' common type.
     *
     * The arm not taken is typed, not evaluated: its diagnostics are quiet. The
     * result is the arm taken, converted to the two arms' common type - so a
     * cast in one arm does not choose the type, which is noted. Nesting past
     * the limit is refused.
     */
    DOperand m_conditional()
    {
        // nested too deeply
        if (++m_depth > DEPTH_LIMIT)
        {
            m_fail(DCProblem::syntax,
                   "the expression nests too deeply",
                   m_peek_token());
            --m_depth;

            return DOperand{};
        }

        DOperand condition = m_logical_or();

        // no ?
        if ( (m_failed) ||
             (!m_peek("?")) )
        {
            --m_depth;

            return condition;
        }

        const DXtok* const question = m_next();
        const bool         truth    = (condition.value.bits != 0);

        // the arm not taken is typed, not evaluated
        if (!truth)
        {
            ++m_quiet;
        }

        DOperand yes = m_expression();

        // the condition false: the first arm not evaluated
        if (!truth)
        {
            --m_quiet;
        }

        // no :
        if (!m_expect(":"))
        {
            --m_depth;

            return DOperand{};
        }

        // the condition true: the second arm not evaluated
        if (truth)
        {
            ++m_quiet;
        }

        DOperand no = m_conditional();

        // back
        if (truth)
        {
            --m_quiet;
        }

        --m_depth;

        // it failed
        if (m_failed)
        {
            return DOperand{};
        }

        const DOperand chosen = truth ? yes : no;
        const DCType   common = usual(m_promote(yes).value.type,
                                      m_promote(no).value.type,
                                      m_settings);

        // a cast's type does not survive ?: when the other arm's differs
        if ( (chosen.cast)                      &&
             (!chosen.value.type.same(common))  &&
             (m_quiet == 0) )
        {
            m_noted(DCProblem::style,
                    "?: gives " + common.name + " whichever arm is taken: the "
                      "arms convert to their common type, so a cast in one "
                      "of them does not choose the result's type",
                    *question);
        }

        DOperand out = m_converted(chosen,
                                   common,
                                   *question,
                                   false);
        out.ub = ( (condition.ub) ||
                   (chosen.ub) );

        return out;
    }

    /**
     * @brief Evaluates a logical or.
     *
     * @return the truth type, 0 or 1.
     *
     * Short-circuited: once one side is true, the rest are typed, not
     * evaluated. The result is the truth type, 0 or 1.
     */
    DOperand m_logical_or()
    {
        DOperand left = m_logical_and();

        // each ||
        while ( (!m_failed) &&
                (m_peek("||")) )
        {
            ++m_at;

            const bool decided = (left.value.bits != 0);

            // decided: the right is not evaluated
            if (decided)
            {
                ++m_quiet;
            }

            const DOperand right = m_logical_and();

            // back
            if (decided)
            {
                --m_quiet;
            }

            DOperand out;
            out.value = make_value(m_truth_type(),
                                   ( (decided) ||
                                     (right.value.bits != 0) )
                                       ? 1u : 0u);
            out.ub    = ( (left.ub) ||
                          ( (!decided) &&
                            (right.ub) ) );
            left      = out;
        }

        return left;
    }

    /**
     * @brief Evaluates a logical and.
     *
     * @return the truth type, 0 or 1.
     *
     * Short-circuited: once one side is false, the rest are typed, not
     * evaluated. The result is the truth type, 0 or 1.
     */
    DOperand m_logical_and()
    {
        DOperand left = m_bit_or();

        // each &&
        while ( (!m_failed) &&
                (m_peek("&&")) )
        {
            ++m_at;

            const bool decided = (left.value.bits == 0);

            // decided: the right is not evaluated
            if (decided)
            {
                ++m_quiet;
            }

            const DOperand right = m_bit_or();

            // back
            if (decided)
            {
                --m_quiet;
            }

            DOperand out;
            out.value = make_value(m_truth_type(),
                                   ( (!decided) &&
                                     (right.value.bits != 0) )
                                       ? 1u : 0u);
            out.ub    = ( (left.ub) ||
                          ( (!decided) &&
                            (right.ub) ) );
            left      = out;
        }

        return left;
    }

    /**
     * @brief Evaluates a bitwise or.
     *
     * @return the operand.
     *
     * Each | to m_arithmetic; || is not one.
     */
    DOperand m_bit_or()
    {
        DOperand left = m_bit_xor();

        // each |, not ||
        while ( (!m_failed)    &&
                (m_peek("|"))  &&
                (!m_peek("||")) )
        {
            const DXtok* const op = m_next();
            left = m_arithmetic(*op,
                                '|',
                                left,
                                m_bit_xor());
        }

        return left;
    }

    /**
     * @brief Evaluates a bitwise xor.
     *
     * @return the operand.
     *
     * Each ^ to m_arithmetic.
     */
    DOperand m_bit_xor()
    {
        DOperand left = m_bit_and();

        // each ^
        while ( (!m_failed) &&
                (m_peek("^")) )
        {
            const DXtok* const op = m_next();
            left = m_arithmetic(*op,
                                '^',
                                left,
                                m_bit_and());
        }

        return left;
    }

    /**
     * @brief Evaluates a bitwise and.
     *
     * @return the operand.
     *
     * Each & to m_arithmetic.
     */
    DOperand m_bit_and()
    {
        DOperand left = m_equality();

        // each &
        while ( (!m_failed) &&
                (m_peek("&")) )
        {
            const DXtok* const op = m_next();
            left = m_arithmetic(*op,
                                '&',
                                left,
                                m_equality());
        }

        return left;
    }

    /**
     * @brief Evaluates an equality.
     *
     * @return the operand.
     *
     * Each == or != to m_compare.
     */
    DOperand m_equality()
    {
        DOperand left = m_relational();

        // each == or !=
        for (;;)
        {
            // failed
            if (m_failed)
            {
                break;
            }

            const char* const which = m_peek("==") ? "=="
                                    : m_peek("!=") ? "!="
                                    : nullptr;

            // neither
            if (which == nullptr)
            {
                break;
            }

            const DXtok* const op = m_next();
            left = m_compare(*op,
                             which,
                             left,
                             m_relational());
        }

        return left;
    }

    /**
     * @brief Evaluates a relation.
     *
     * @return the operand.
     *
     * Each <, >, <= or >= to m_compare.
     */
    DOperand m_relational()
    {
        DOperand left = m_shift();

        // each comparison
        for (;;)
        {
            // failed
            if (m_failed)
            {
                break;
            }

            const char* const which = m_peek("<")  ? "<"
                                    : m_peek(">")  ? ">"
                                    : m_peek("<=") ? "<="
                                    : m_peek(">=") ? ">="
                                                 : nullptr;

            // none
            if (which == nullptr)
            {
                break;
            }

            const DXtok* const op = m_next();
            left = m_compare(*op,
                             which,
                             left,
                             m_shift());
        }

        return left;
    }

    /**
     * @brief Evaluates a shift.
     *
     * @return the operand.
     *
     * Each << or >> to m_shifted.
     */
    DOperand m_shift()
    {
        DOperand left = m_additive();

        // each shift
        for (;;)
        {
            // failed
            if (m_failed)
            {
                break;
            }

            const bool to_left  = m_peek("<<");
            const bool to_right = m_peek(">>");

            // neither
            if ( (!to_left) &&
                 (!to_right) )
            {
                break;
            }

            const DXtok* const op = m_next();
            left = m_shifted(*op,
                             to_left,
                             left,
                             m_additive());
        }

        return left;
    }

    /**
     * @brief Evaluates an addition or subtraction.
     *
     * @return the operand.
     *
     * Each + or - to m_arithmetic.
     */
    DOperand m_additive()
    {
        DOperand left = m_multiplicative();

        // each + or -
        for (;;)
        {
            // failed
            if (m_failed)
            {
                break;
            }

            const char which = m_peek("+") ? '+' : m_peek("-") ? '-' : '\0';

            // neither
            if (which == '\0')
            {
                break;
            }

            const DXtok* const op = m_next();
            left = m_arithmetic(*op,
                                which,
                                left,
                                m_multiplicative());
        }

        return left;
    }

    /**
     * @brief Evaluates a multiplication, division or remainder.
     *
     * @return the operand.
     *
     * Each *, / or % to m_arithmetic.
     */
    DOperand m_multiplicative()
    {
        DOperand left = m_cast();

        // each *, / or %
        for (;;)
        {
            // failed
            if (m_failed)
            {
                break;
            }

            const char which = m_peek("*") ? '*'
                             : m_peek("/") ? '/'
                             : m_peek("%") ? '%'
                                         : '\0';

            // none
            if (which == '\0')
            {
                break;
            }

            const DXtok* const op = m_next();
            left = m_arithmetic(*op,
                                which,
                                left,
                                m_cast());
        }

        return left;
    }

    /**
     * @brief Evaluates a cast.
     *
     * @return the operand.
     *
     * ( type ) and a cast expression, converted; a pointer, a type that is not
     * an integer, and a compound literal are refused. Without a type in the
     * parentheses, a unary expression.
     */
    DOperand m_cast()
    {
        // no ( type )
        if ( (m_failed)      ||
             (!m_peek("("))  ||
             (!m_type_start(1)) )
        {
            return m_unary();
        }

        const DXtok* const open    = m_next();
        DCType             target;
        bool               pointer = false;

        // the type, or its ), does not read
        if ( (!m_type_name(target,
                           pointer)) ||
             (!m_expect(")")) )
        {
            return DOperand{};
        }

        // a compound literal
        if (m_peek("{"))
        {
            m_fail(DCProblem::not_integer,
                   "a compound literal is not an integer constant",
                   open);

            return DOperand{};
        }

        const DOperand inner = m_cast();

        // it failed
        if (m_failed)
        {
            return DOperand{};
        }

        // a pointer, or no integer
        if (pointer)
        {
            m_fail(DCProblem::not_integer,
                   "a cast to a pointer, or to a type that is not an integer, "
                   "is not an integer constant",
                   open);

            return DOperand{};
        }

        return m_converted(inner,
                           m_widened(target),
                           *open,
                           true);
    }

    /**
     * @brief Evaluates a unary expression.
     *
     * @return the operand.
     *
     * +, -, ~ and ! on a cast expression; sizeof and alignof; else a primary.
     * Taking an address, dereferencing, `++`, `--` and `=` are refused.
     */
    DOperand m_unary()
    {
        const DXtok* at = m_peek_token();

        // the end
        if (at == nullptr)
        {
            m_fail(DCProblem::syntax,
                   "the expression ends early",
                   m_last_token());

            return DOperand{};
        }

        // a unary operator
        if ( (m_punct(*at,
                      "+"))  ||
             (m_punct(*at,
                      "-"))  ||
             (m_punct(*at,
                      "~"))  ||
             (m_punct(*at,
                      "!")) )
        {
            const DXtok&   op    = *m_next();
            const DOperand value = m_cast();

            // it failed
            if (m_failed)
            {
                return DOperand{};
            }

            return m_unary_op(op,
                              value);
        }

        // an address or a dereference
        if ( (at->tok.is("&")) ||
             (at->tok.is("*")) )
        {
            m_fail(DCProblem::not_integer,
                   "an address or a dereference is not an integer constant",
                   at);

            return DOperand{};
        }

        // an assignment, or `++` or `--`
        if ( (at->tok.is("++"))  ||
             (at->tok.is("--"))  ||
             (at->tok.is("=")) )
        {
            m_fail(DCProblem::syntax,
                   "'" + at->tok.text + "' is not allowed in a constant "
                   "expression",
                   at);

            return DOperand{};
        }

        // sizeof or alignof
        if ( (at->tok.named("sizeof"))   ||
             (at->tok.named("alignof"))  ||
             (at->tok.named("_Alignof")) )
        {
            return m_size_of();
        }

        return m_primary();
    }

    /**
     * @brief Applies a unary operator.
     *
     * @param[in] _op     the operator's token.
     * @param[in] _value  the operand.
     * @return the operand.
     *
     * ! gives the truth type; ~ and - work on the promoted value, and negating
     * a signed type's least value overflows, which is undefined.
     */
    DOperand m_unary_op(
        const DXtok&    _op,
        const DOperand& _value
    )
    {
        // !
        if (m_punct(_op,
                    "!"))
        {
            DOperand out;
            out.value = make_value(m_truth_type(),
                                   (_value.value.bits == 0) ? 1u : 0u);
            out.ub    = _value.ub;

            return out;
        }

        DOperand out = m_promote(_value);

        // ~
        if (m_punct(_op,
                    "~"))
        {
            out.value = make_value(out.value.type,
                                   ~out.value.bits);

            return out;
        }

        // -
        if (m_punct(_op,
                    "-"))
        {
            // a signed type's least value
            if ( (out.value.type.is_signed)                           &&
                 (out.value.as_signed() == type_min(out.value.type))  &&
                 (!out.ub) )
            {
                m_undefined(out,
                            "-(" + value_text(out.value) + ") overflows " +
                              out.value.type.name,
                            _op);

                return out;
            }

            out.value = make_value(out.value.type,
                                   DU64(0) - out.value.bits);
        }

        return out;
    }

    /**
     * @brief Evaluates sizeof or alignof.
     *
     * @return the size, size_t's.
     *
     * The size of a type, or of an expression typed but not evaluated; a
     * pointer is 4 or 8 bytes by the data model. alignof takes only a type. The
     * size is size_t's, the type's bits over 8, at least 1.
     */
    DOperand m_size_of()
    {
        const DXtok* word_token = m_next();
        const bool   of_type    = ( (m_peek("(")) &&
                                    (m_type_start(1)) );
        DCType       measured;

        // of a type
        if (of_type)
        {
            bool pointer = false;

            ++m_at;

            // the type, or its ), does not read
            if ( (!m_type_name(measured,
                               pointer)) ||
                 (!m_expect(")")) )
            {
                return DOperand{};
            }

            // a pointer
            if (pointer)
            {
                measured.bits = (m_settings.model == DDataModel::ilp32) ? 32
                                                                        : 64;
            }
        }
        else if (!word_token->tok.named("sizeof"))
        {
            m_fail(DCProblem::syntax,
                   word_token->tok.text + " takes a type",
                   word_token);

            return DOperand{};
        }
        else
        {
            ++m_quiet;

            const DOperand inside = m_unary();

            --m_quiet;
            measured = inside.value.type;
        }

        // it failed
        if (m_failed)
        {
            return DOperand{};
        }

        DOperand out;
        out.value = make_value(m_widened(m_size_type()),
                               static_cast<DU64>(std::max(8,
                                                          measured.bits) / 8));

        return out;
    }

    /**
     * @brief Evaluates a primary expression.
     *
     * @return the operand.
     *
     * A number or character, a name, or a parenthesized expression; a string,
     * or any other token, is refused.
     */
    DOperand m_primary()
    {
        const DXtok* at = m_next();

        // the end
        if (at == nullptr)
        {
            m_fail(DCProblem::syntax,
                   "the expression ends early",
                   m_last_token());

            return DOperand{};
        }

        // each kind of token
        switch (at->tok.kind)
        {
            case DCClass::number:
            case DCClass::character:
                return m_literal(*at);

            case DCClass::string:
                m_fail(DCProblem::not_integer,
                       "a string is not an integer: " + at->tok.text,
                       at);

                return DOperand{};

            case DCClass::identifier:
                return m_name(*at);

            case DCClass::punctuator:
                break;

            default:
                m_fail(DCProblem::syntax,
                       "'" + at->tok.text + "' cannot begin an operand",
                       at);

                return DOperand{};
        }

        // a parenthesized expression
        if (at->tok.is("("))
        {
            const DOperand inner = m_expression();

            // no )
            if (!m_expect(")"))
            {
                return DOperand{};
            }

            return inner;
        }

        m_fail(DCProblem::syntax,
               "'" + at->tok.text + "' cannot begin an operand",
               at);

        return DOperand{};
    }

    /**
     * @brief Evaluates a literal.
     *
     * @param[in] _token  the token.
     * @return the operand.
     *
     * Decoded: a floating-point number, a user-defined literal, a malformed one
     * and one past 64 bits are refused; a character is its own; an integer
     * takes the type its suffix and base give it, with a note when it is too
     * big for every signed type.
     */
    DOperand m_literal(
        const DXtok& _token
    )
    {
        const DCLiteral decoded = decode_literal(_token.tok,
                                                 m_settings.level,
                                                 m_settings.model);
        DOperand        out;

        // floating-point
        if (decoded.floating)
        {
            m_fail(DCProblem::not_integer,
                   _token.tok.text + " is floating-point, not an integer",
                   &_token);

            return out;
        }

        // malformed
        if (!decoded.ok)
        {
            m_fail(DCProblem::syntax,
                   _token.tok.text + ": " + decoded.error,
                   &_token);

            return out;
        }

        // user-defined
        if (decoded.user_suffix)
        {
            m_fail(DCProblem::not_integer,
                   _token.tok.text + " is a user-defined literal",
                   &_token);

            return out;
        }

        // past 64 bits
        if (decoded.overflow)
        {
            m_fail(DCProblem::syntax,
                   _token.tok.text + " does not fit in 64 bits",
                   &_token);

            return out;
        }

        // a character
        if (decoded.character)
        {
            out.value = m_character(decoded);

            return out;
        }

        DCType      type;
        std::string problem;

        // no type for it
        if (!literal_type(decoded,
                          m_settings,
                          type,
                          problem))
        {
            m_fail(DCProblem::not_integer,
                   problem,
                   &_token);

            return out;
        }

        // a note on its type
        if (!problem.empty())
        {
            m_noted(DCProblem::implementation,
                    _token.tok.text + " " + problem,
                    _token);
        }

        out.value = make_value(m_widened(type),
                               decoded.value);

        return out;
    }

    /**
     * @brief Says a character literal's value.
     *
     * @param[in] _literal  the literal, decoded.
     * @return the value.
     *
     * a character literal's value: in C an int, the char's value when it is one
     * character; in C++ a char. A wide literal is its type's.
     */
    DCValue m_character(
        const DCLiteral& _literal
    ) const
    {
        DCType type;

        // each encoding's type
        switch (_literal.encoding)
        {
            case 1:
                (void)typedef_type("wchar_t",
                                   m_settings,
                                   type);
                break;

            case 3:
                (void)typedef_type("char16_t",
                                   m_settings,
                                   type);
                break;

            case 4:
                (void)typedef_type("char32_t",
                                   m_settings,
                                   type);
                break;

            case 2:
                type = ( (m_cpp) &&
                         (m_settings.level >= DStandard::cpp20) )
                           ? make_type(RANK_CHAR,
                                       false,
                                       m_settings,
                                       "char8_t")
                           : make_type(RANK_CHAR,
                                       false,
                                       m_settings);
                break;

            default:
                // C's multi-character constant: an int
                if ( (!m_cpp) &&
                     (_literal.multichar) )
                {
                    return make_value(m_widened(m_int_type()),
                                      _literal.value);
                }

                type = make_type(RANK_CHAR,
                                 true,
                                 m_settings,
                                 "char");
                break;
        }

        const DCValue made = make_value(type,
                                        _literal.value);

        // C's 'x' is an int holding the char's value
        if ( (!m_cpp) &&
             (_literal.encoding == 0) )
        {
            return make_value(m_widened(m_int_type()),
                              made.bits);
        }

        return make_value(m_widened(type),
                          made.bits);
    }

    /**
     * @brief Evaluates a name.
     *
     * @param[in] _token  the token.
     * @return the operand.
     *
     * true and false where the level has them; nullptr and this are refused;
     * static_cast and its kin, or a type's name, begin a cast. Otherwise the
     * name's value from m_names_known; one followed by ( is a call of what is
     * not a function-like macro.
     */
    DOperand m_name(
        const DXtok& _token
    )
    {
        const std::string& text = _token.tok.text;

        // true or false, where the level has them
        if ( ( (m_cpp) ||
               (m_settings.level == DStandard::c23) ) &&
             ( (text == "true") ||
               (text == "false") ) )
        {
            DOperand out;
            out.value = make_value(m_widened(make_type(RANK_BOOL,
                                                       false,
                                                       m_settings)),
                                   (text == "true") ? 1u : 0u);

            return out;
        }

        // nullptr or this
        if ( (text == "nullptr") ||
             (text == "this") )
        {
            m_fail(DCProblem::not_integer,
                   text + " is not an integer",
                   &_token);

            return DOperand{};
        }

        // a named cast
        if ( (m_cpp) &&
             ( (text == "static_cast")       ||
               (text == "reinterpret_cast")  ||
               (text == "const_cast")        ||
               (text == "dynamic_cast") ) )
        {
            return m_named_cast(_token);
        }

        // C++'s T(x) and T{x}: the name begins a type
        --m_at;

        // a type's name: a functional cast
        if ( (m_cpp) &&
             (m_type_start(0)) )
        {
            return m_functional_cast();
        }

        ++m_at;

        const auto known = m_known.find(text);

        // no value
        if (known == m_known.end())
        {
            m_fail(DCProblem::syntax,
                   "'" + text + "' cannot be used in an expression",
                   &_token);

            return DOperand{};
        }

        // a call
        if (m_peek("("))
        {
            m_fail(DCProblem::syntax,
                   text + "(...) is a call, and " + text + " is not a "
                   "function-like macro",
                   &_token);

            return DOperand{};
        }

        DOperand out;
        out.value = known->second;
        out.value = make_value(m_widened(out.value.type),
                               out.value.bits);

        return out;
    }

    /**
     * @brief Evaluates a named cast: static_cast<type>(expression) only.
     *
     * @param[in] _token  the cast's name.
     * @return the operand.
     *
     * static_cast<type>(expression) only; the other casts are not allowed in a
     * constant expression, nor a cast to a pointer.
     */
    DOperand m_named_cast(
        const DXtok& _token
    )
    {
        // not static_cast
        if (!_token.tok.named("static_cast"))
        {
            m_fail(DCProblem::not_integer,
                   _token.tok.text + " is not allowed in a constant expression",
                   &_token);

            return DOperand{};
        }

        DCType target;
        bool   pointer = false;

        // the <type>( does not read
        if ( (!m_expect("<"))         ||
             (!m_type_name(target,
                           pointer))  ||
             (!m_expect(">"))         ||
             (!m_expect("(")) )
        {
            return DOperand{};
        }

        const DOperand inner = m_expression();

        // no )
        if (!m_expect(")"))
        {
            return DOperand{};
        }

        // to a pointer
        if (pointer)
        {
            m_fail(DCProblem::not_integer,
                   "a cast to a pointer is not an integer constant",
                   &_token);

            return DOperand{};
        }

        return m_converted(inner,
                           m_widened(target),
                           _token,
                           true);
    }

    /**
     * @brief Evaluates C++'s functional cast: T(x) and T{x}.
     *
     * @return the operand.
     *
     * C++'s T(x) and T{x}, with T() and T{} zero; converted, unless the type is
     * a pointer.
     */
    DOperand m_functional_cast()
    {
        const DXtok* const start   = m_peek_token();
        DCType             target;
        bool               pointer = false;

        // the type does not read
        if (!m_type_name(target,
                         pointer))
        {
            return DOperand{};
        }

        const bool braces = m_peek("{");

        // a type with no ( or {
        if ( (!braces) &&
             (!m_peek("(")) )
        {
            m_fail(DCProblem::syntax,
                   "a type where a value should be",
                   start);

            return DOperand{};
        }

        ++m_at;

        DOperand inner;

        // T() and T{} are zero
        if (m_peek(braces ? "}" : ")"))
        {
            inner.value = make_value(m_int_type(),
                                     0);
        }
        else
        {
            inner = m_expression();
        }

        // no closing bracket, or a pointer
        if ( (!m_expect(braces ? "}" : ")")) ||
             (pointer) )
        {
            // a pointer
            if (pointer)
            {
                m_fail(DCProblem::not_integer,
                       "a pointer is not an integer constant",
                       start);
            }

            return DOperand{};
        }

        return m_converted(inner,
                           m_widened(target),
                           *start,
                           true);
    }

    // arithmetic

    /**
     * @brief Applies an arithmetic or bitwise operator.
     *
     * @param[in] _op     the operator's token.
     * @param[in] _which  the operator.
     * @param[in] _left   the left operand.
     * @param[in] _right  the right operand.
     * @return the operand.
     *
     * Both promoted and given their common type; undefined behaviour in either
     * passes on. An | that sets no bit the other did not is noted. |, ^ and &
     * on the bits; / and % by zero are undefined; an unsigned type wraps; a
     * signed one's overflow is undefined.
     *
     * Long on purpose: a case for each operator, each with C's rule for it.
     */
    DOperand m_arithmetic(
        const DXtok&    _op,
        char            _which,
        const DOperand& _left,
        const DOperand& _right
    )
    {
        // failed
        if (m_failed)
        {
            return DOperand{};
        }

        const DOperand a      = m_promote(_left);
        const DOperand b      = m_promote(_right);
        const DCType   common = usual(a.value.type,
                                      b.value.type,
                                      m_settings);
        const DCValue  x      = make_value(common,
                                           a.value.bits);
        const DCValue  y      = make_value(common,
                                           b.value.bits);

        DOperand out;
        out.ub    = ( (a.ub) ||
                      (b.ub) );
        out.value = make_value(common,
                               0);

        // undefined behaviour already
        if (out.ub)
        {
            return out;
        }

        const std::string spelled_op(1,
                                     _which);
        const std::string shown = value_text(x) + " " + spelled_op + " " +
                                  value_text(y);

        // an | that adds no bit
        if ( (_which == '|')  &&
             (x.bits != 0)    &&
             (y.bits != 0)    &&
             ( ((x.bits & y.bits) == y.bits) ||
               ((x.bits & y.bits) == x.bits) ) )
        {
            const bool    right = ((x.bits & y.bits) == y.bits);
            const DCValue inner = right ? y : x;
            const DCValue outer = right ? x : y;

            m_noted(DCProblem::style,
                    "'|' adds nothing: 0x" +
                      format_hex(inner.bits & mask_of(common.bits),
                                 0,
                                 true) +
                      " is already set in 0x" +
                      format_hex(outer.bits & mask_of(common.bits),
                                 0,
                                 true),
                    _op);
        }

        // the bitwise operators
        switch (_which)
        {
            case '|':
                out.value = make_value(common,
                                       x.bits | y.bits);

                return out;

            case '^':
                out.value = make_value(common,
                                       x.bits ^ y.bits);

                return out;

            case '&':
                out.value = make_value(common,
                                       x.bits & y.bits);

                return out;

            default:
                break;
        }

        // / or % by zero
        if ( ( (_which == '/') ||
               (_which == '%') ) &&
             (y.bits == 0) )
        {
            m_undefined(out,
                        shown + ": " +
                          ((_which == '/') ? "division" : "remainder") +
                          " by zero",
                        _op);

            return out;
        }

        // unsigned: wraps
        if (!common.is_signed)
        {
            const DU64 mask = mask_of(common.bits);
            DU64       raw  = 0;

            // each operator
            switch (_which)
            {
                case '+': raw = x.bits + y.bits; break;
                case '-': raw = x.bits - y.bits; break;
                case '*': raw = x.bits * y.bits; break;
                case '/': raw = (x.bits & mask) / (y.bits & mask); break;
                default:  raw = (x.bits & mask) % (y.bits & mask); break;
            }

            out.value = make_value(common,
                                   raw);

            return out;
        }

        DI64 result = 0;

        // signed overflow
        if (!m_signed_op(_which,
                         x.as_signed(),
                         y.as_signed(),
                         common,
                         result))
        {
            m_undefined(out,
                        shown + " overflows " + common.name,
                        _op);

            return out;
        }

        out.value = make_value(common,
                               static_cast<DU64>(result));

        return out;
    }

    /**
     * @brief Does an operation on signed values exactly.
     *
     * @param[in]  _which  the operator: + - * / or %.
     * @param[in]  _a      the left value.
     * @param[in]  _b      the right value, not 0 for / and %.
     * @param[in]  _type   the type the result must fit.
     * @param[out] _out    the result.
     * @return `true` if the result fits the type; `false` for one that does
     *         not, which C calls undefined.
     *
     * 64-bit overflow is caught before it can happen; a narrower type's is
     * caught in 64 bits.
     */
    static
    bool m_signed_op(
        char          _which,
        DI64          _a,
        DI64          _b,
        const DCType& _type,
        DI64&         _out
    )
    {
        const DI64 high = static_cast<DI64>(mask_of(64) >> 1);
        const DI64 low  = -high - 1;
        DI64       r    = 0;

        // each operator
        switch (_which)
        {
            case '+':
                // a sum past either end
                if ( ( (_b > 0) &&
                       (_a > high - _b) ) ||
                     ( (_b < 0) &&
                       (_a < low - _b) ) )
                {
                    return false;
                }

                r = _a + _b;
                break;

            case '-':
                // a difference past either end
                if ( ( (_b < 0) &&
                       (_a > high + _b) ) ||
                     ( (_b > 0) &&
                       (_a < low + _b) ) )
                {
                    return false;
                }

                r = _a - _b;
                break;

            case '*':
                // a product, neither factor 0
                if ( (_a != 0) &&
                     (_b != 0) )
                {
                    const bool over =
                        (_a > 0) ? ( (_b > 0) ? (_a > high / _b)
                                              : (_b < low / _a) )
                                 : ( (_b > 0) ? (_a < low / _b)
                                              : (_b < high / _a) );

                    // past either end
                    if (over)
                    {
                        return false;
                    }
                }

                r = _a * _b;
                break;

            case '/':
            case '%':
                // the least value over -1
                if ( (_a == type_min(_type)) &&
                     (_b == -1) )
                {
                    return false;
                }

                r = (_which == '/') ? (_a / _b) : (_a % _b);
                break;

            default:
                break;
        }

        // outside a narrower type
        if ( (r < type_min(_type)) ||
             ( (r > 0) &&
               (static_cast<DU64>(r) > type_max(_type)) ) )
        {
            return false;
        }

        _out = r;

        return true;
    }

    /**
     * @brief Applies a shift.
     *
     * @param[in] _op     the operator's token.
     * @param[in] _left   whether it is to the left.
     * @param[in] _value  the value shifted.
     * @param[in] _count  the count.
     * @return the operand.
     *
     * A shift: the left operand promoted gives the type, the right is promoted
     * on its own. A negative count, or one not less than the width, is
     * undefined everywhere; a signed left shift is undefined as the level says
     * (see DShiftRule); a negative value shifted right is
     * implementation-defined before C++20, and arithmetic everywhere.
     *
     * Long on purpose: the shift's rules side by side - by direction,
     * signedness and level - so each can be read against the others.
     */
    DOperand m_shifted(
        const DXtok&    _op,
        bool            _left,
        const DOperand& _value,
        const DOperand& _count
    )
    {
        // failed
        if (m_failed)
        {
            return DOperand{};
        }

        const DOperand a    = m_promote(_value);
        const DOperand b    = m_promote(_count);
        const DCType   type = a.value.type;

        DOperand out;
        out.ub    = ( (a.ub) ||
                      (b.ub) );
        out.value = make_value(type,
                               0);

        // undefined behaviour already
        if (out.ub)
        {
            return out;
        }

        const bool        negative = b.value.negative();
        const std::string count    = value_text(b.value);

        // a negative count
        if (negative)
        {
            m_undefined(out,
                        "shift count " + count + " is negative",
                        _op);

            return out;
        }

        // a count as wide as the type, or wider
        if (b.value.bits >= static_cast<DU64>(type.bits))
        {
            m_undefined(out,
                        "shift count " + count + " is not less than the " +
                          format_dec(static_cast<DU64>(type.bits)) +
                          "-bit width of " + type.name,
                        _op);

            return out;
        }

        const int amount = static_cast<int>(b.value.bits);

        // a right shift
        if (!_left)
        {
            // of a negative value
            if (a.value.negative())
            {
                // implementation-defined before C++20
                if ( (!m_cpp) ||
                     (m_settings.level < DStandard::cpp20) )
                {
                    m_noted(DCProblem::implementation,
                            "shifting the negative " + value_text(a.value) +
                              " right is implementation-defined; it is "
                              "arithmetic here",
                            _op);
                }

                // arithmetic, without relying on >> of a negative
                out.value = make_value(type,
                                       ~((~a.value.bits) >> amount));

                return out;
            }

            out.value = make_value(type,
                                   a.value.bits >> amount);

            return out;
        }

        const DU64 raw = a.value.bits << amount;

        // a signed left shift, where it can be undefined
        if ( (type.is_signed) &&
             (m_rule != DShiftRule::modular) )
        {
            // of a negative value
            if (a.value.negative())
            {
                m_undefined(out,
                            "shifting the negative " + value_text(a.value) +
                              " left is undefined",
                            _op);

                return out;
            }

            // what may be shifted out: nothing at all, or the sign bit too
            const DU64 room = (m_rule == DShiftRule::strict)
                                 ? (type_max(type) >> amount)
                                 : (mask_of(type.bits) >> amount);

            // bits shifted out that may not be
            if (a.value.bits > room)
            {
                m_undefined(out,
                            value_text(a.value) + " << " + count +
                              " overflows " + type.name,
                            _op);

                return out;
            }
        }

        out.value = make_value(type,
                               raw);

        return out;
    }

    /**
     * @brief Applies a comparison.
     *
     * @param[in] _op     the operator's token.
     * @param[in] _which  the operator.
     * @param[in] _left   the left operand.
     * @param[in] _right  the right operand.
     * @return the truth type, 0 or 1.
     *
     * Both promoted and given their common type, a negative signed value
     * meeting an unsigned type noted; compared signed or unsigned as that type
     * is. The result is the truth type, 0 or 1.
     */
    DOperand m_compare(
        const DXtok&    _op,
        const char*     _which,
        const DOperand& _left,
        const DOperand& _right
    )
    {
        // failed
        if (m_failed)
        {
            return DOperand{};
        }

        const DOperand    a      = m_promote(_left);
        const DOperand    b      = m_promote(_right);
        const DCType      common = usual(a.value.type,
                                         b.value.type,
                                         m_settings);
        const DCValue     x      = make_value(common,
                                              a.value.bits);
        const DCValue     y      = make_value(common,
                                              b.value.bits);
        const std::string which  = _which;

        // a negative signed value meeting an unsigned type
        if (!common.is_signed)
        {
            const DOperand& turned = a.value.negative() ? a
                                  : b.value.negative() ? b
                                                       : a;

            // a negative value turned unsigned
            if (turned.value.negative())
            {
                m_noted(DCProblem::style,
                        value_text(turned.value) + " becomes " +
                          format_dec(make_value(common,
                                                turned.value.bits).bits) +
                          " when compared with " + common.name,
                        _op);
            }
        }

        bool truth = false;

        // compared signed, or unsigned
        if (common.is_signed)
        {
            const DI64 l = x.as_signed();
            const DI64 r = y.as_signed();

            truth = (which == "==") ? (l == r)
                  : (which == "!=") ? (l != r)
                  : (which == "<")  ? (l < r)
                  : (which == ">")  ? (l > r)
                  : (which == "<=") ? (l <= r)
                                    : (l >= r);
        }
        else
        {
            const DU64 l = x.bits;
            const DU64 r = y.bits;

            truth = (which == "==") ? (l == r)
                  : (which == "!=") ? (l != r)
                  : (which == "<")  ? (l < r)
                  : (which == ">")  ? (l > r)
                  : (which == "<=") ? (l <= r)
                                    : (l >= r);
        }

        DOperand out;
        out.ub    = ( (a.ub) ||
                      (b.ub) );
        out.value = make_value(m_truth_type(),
                               truth ? 1u : 0u);

        return out;
    }

    const DCSettings&              m_settings;
    const DCScope&                 m_scope;
    const DCEnv&                   m_env;
    const DExpander&               m_expander;
    bool                           m_if_mode;
    DCResult&                      m_result;
    bool                           m_cpp    = false;
    DShiftRule                     m_rule   = DShiftRule::strict;
    const std::vector<DXtok>*      m_tokens = nullptr;
    std::size_t                    m_at     = 0;
    bool                           m_failed = false;
    int                            m_quiet  = 0;
    int                            m_depth  = 0;
    std::map<std::string, DCValue> m_known;
    std::set<std::string>          m_said;
};

/**
 * @brief Takes scanned tokens as the expander's, comments left out.
 *
 * @param[in] _tokens  the tokens.
 * @return the tokens.
 */
std::vector<DXtok>
as_xtoks(
    const std::vector<DCToken>& _tokens
)
{
    std::vector<DXtok> out;

    // each token
    for (const DCToken& each : _tokens)
    {
        // a comment
        if (each.kind == DCClass::comment)
        {
            continue;
        }

        DXtok made;
        made.tok = each;
        out.push_back(std::move(made));
    }

    return out;
}

/**
 * @brief Spells tokens, trimmed, under the name the evaluation's text is shown
 *        by.
 *
 * @param[in] _tokens  the tokens.
 * @return the text.
 */
std::string
spelled_x(
    const std::vector<DXtok>& _tokens
)
{
    return trimmed(_tokens);
}


//==============================================================================
// 5.  SUGGESTIONS
//==============================================================================

/**
 * @brief Splits a name into its words: the runs between underscores,
 *        upper-cased.
 *
 * @param[in] _name  the name.
 * @return the words.
 *
 * The runs between underscores, upper-cased; empty runs are none.
 */
std::vector<std::string>
words_of(
    const std::string& _name
)
{
    std::vector<std::string> out;
    std::string              current;

    // each character
    for (char each : _name)
    {
        // an underscore: a word's end
        if (each == '_')
        {
            // a word before it
            if (!current.empty())
            {
                out.push_back(current);
                current.clear();
            }

            continue;
        }

        current += static_cast<char>(
            std::toupper(static_cast<unsigned char>(each)));
    }

    // the last word
    if (!current.empty())
    {
        out.push_back(current);
    }

    return out;
}

/**
 * @brief Measures the edit distance between two names: Levenshtein's, a swap of
 *        two neighbours one edit.
 *
 * @param[in] _a  one.
 * @param[in] _b  the other.
 * @return the distance.
 *
 * Levenshtein's, with a swap of two neighbours counted as one edit.
 */
int
edit_distance(
    const std::string& _a,
    const std::string& _b
)
{
    const std::size_t n = _a.size();
    const std::size_t m = _b.size();
    std::vector<std::vector<int>> d(n + 1,
                                    std::vector<int>(m + 1,
                                                     0));

    // the first column
    for (std::size_t i = 0; i <= n; ++i)
    {
        d[i][0] = static_cast<int>(i);
    }

    // the first row
    for (std::size_t j = 0; j <= m; ++j)
    {
        d[0][j] = static_cast<int>(j);
    }

    // each row
    for (std::size_t i = 1; i <= n; ++i)
    {
        // each cell
        for (std::size_t j = 1; j <= m; ++j)
        {
            const int cost = (_a[i - 1] == _b[j - 1]) ? 0 : 1;

            d[i][j] = std::min({ d[i - 1][j] + 1,
                                 d[i][j - 1] + 1,
                                 d[i - 1][j - 1] + cost });

            // two neighbours swapped
            if ( (i > 1)                   &&
                 (j > 1)                   &&
                 (_a[i - 1] == _b[j - 2])  &&
                 (_a[i - 2] == _b[j - 1]) )
            {
                d[i][j] = std::min(d[i][j],
                                   d[i - 2][j - 2] + 1);
            }
        }
    }

    return d[n][m];
}

/**
 * @brief Whether one word abbreviates another.
 *
 * @param[in] _short  the shorter word.
 * @param[in] _long   the longer one.
 * @return `true` for a word of at least two letters, shorter than the other,
 *         beginning as it does, with the rest of its letters in the other's
 *         order.
 */
bool
abbreviates(
    const std::string& _short,
    const std::string& _long
)
{
    // too short, no shorter, or not beginning alike
    if ( (_short.size() < 2)              ||
         (_short.size() >= _long.size())  ||
         (_short[0] != _long[0]) )
    {
        return false;
    }

    std::size_t at = 0;

    // each letter of the longer
    for (char each : _long)
    {
        // the next of the shorter's
        if ( (at < _short.size()) &&
             (_short[at] == each) )
        {
            ++at;
        }
    }

    return (at == _short.size());
}

/**
 * @brief Says what replacing one word by another costs.
 *
 * @param[in] _a  one.
 * @param[in] _b  the other.
 * @return the cost.
 *
 * what replacing one word by another costs: nothing for the same word, half for
 * a mistyping or an abbreviation, and too much for any other.
 */
double
related(
    const std::string& _a,
    const std::string& _b
)
{
    // the same word
    if (_a == _b)
    {
        return 0.0;
    }

    // an abbreviation, either way
    if ( (abbreviates(_a,
                      _b)) ||
         (abbreviates(_b,
                      _a)) )
    {
        return 0.5;
    }

    // one edit apart, in words of three letters or more
    if ( (std::min(_a.size(),
                   _b.size()) >= 3) &&
         (edit_distance(_a,
                        _b) == 1) )
    {
        return 0.5;
    }

    return 1000.0;
}

/**
 * @brief Compares two names a word at a time.
 *
 * @param[in] _a  one name's words.
 * @param[in] _b  the other's.
 * @return the cost.
 *
 * two names compared a word at a time; a word added or left out costs 0.6.
 */
double
distance(
    const std::vector<std::string>& _a,
    const std::vector<std::string>& _b
)
{
    const double      gap = 0.6;
    const std::size_t n   = _a.size();
    const std::size_t m   = _b.size();
    std::vector<std::vector<double>> d(n + 1,
                                       std::vector<double>(m + 1,
                                                           0.0));

    // the first column
    for (std::size_t i = 0; i <= n; ++i)
    {
        d[i][0] = gap * static_cast<double>(i);
    }

    // the first row
    for (std::size_t j = 0; j <= m; ++j)
    {
        d[0][j] = gap * static_cast<double>(j);
    }

    // each row
    for (std::size_t i = 1; i <= n; ++i)
    {
        // each cell
        for (std::size_t j = 1; j <= m; ++j)
        {
            d[i][j] = std::min({ d[i - 1][j] + gap,
                                 d[i][j - 1] + gap,
                                 d[i - 1][j - 1] + related(_a[i - 1],
                                                           _b[j - 1]) });
        }
    }

    return d[n][m];
}

}  // anonymous namespace


//==============================================================================
// 6.  THE PUBLIC FACE
//==============================================================================

/*
DCDiagnostic::text
  The chain of invocations, innermost first, each in the next, then the message.
*/
std::string DCDiagnostic::text() const
{
    std::string out;

    // each invocation, innermost first
    for (std::size_t i = 0; i < chain.size(); ++i)
    {
        out += ((i == 0) ? "" : " in ") + chain[i];
    }

    return out.empty() ? message : out + ": " + message;
}

/*
DCResult::first
  The first diagnostic at the level or above, in the order they were given.
*/
const DCDiagnostic* DCResult::first(
    DCLevel _level
) const
{
    // each diagnostic
    for (const DCDiagnostic& each : diagnostics)
    {
        // at the level or above
        if (each.level >= _level)
        {
            return &each;
        }
    }

    return nullptr;
}

/*
read_params
  Split at commas, each trimmed: a name, ... for the variadic part, or GNU's
name... for a named one. Empty text is no parameters; an empty one between
commas, ... before the last, a name that is no identifier and a name given twice
are refused. Only a list read whole makes the macro function-like.
  Long on purpose: it is a parser, taking each parameter's forms and refusals in
the order C states them.
*/
bool
read_params(
    const std::string& _text,
    DCMacro&           _macro,
    std::string&       _error
)
{
    _macro.params.clear();
    _macro.variadic      = false;
    _macro.variadic_name = "__VA_ARGS__";

    std::size_t at = 0;

    // each parameter between commas
    while (at <= _text.size())
    {
        const std::size_t comma = _text.find(',',
                                             at);
        const std::size_t end   = (comma == std::string::npos) ? _text.size()
                                                               : comma;
        std::string       one   = _text.substr(at,
                                               end - at);

        // trimmed
        while ( (!one.empty()) &&
                (std::isspace(static_cast<unsigned char>(one.back()))) )
        {
            one.pop_back();
        }

        const std::size_t first = one.find_first_not_of(" \t\r\n");

        one = (first == std::string::npos) ? std::string() : one.substr(first);

        // empty
        if (one.empty())
        {
            // "" is no parameters; an empty one between commas is an error
            if ( (_text.find_first_not_of(" \t\r\n") != std::string::npos) )
            {
                _error = "a parameter is missing between commas";

                return false;
            }

            break;
        }

        // a parameter after ...
        if (_macro.variadic)
        {
            _error = "'...' must be the last parameter";

            return false;
        }

        // ...
        if (one == "...")
        {
            _macro.variadic = true;
        }
        else if ( (one.size() > 3) &&
                  (one.compare(one.size() - 3,
                               3,
                               "...") == 0) )
        {
            // GNU's named variadic parameter, args...
            _macro.variadic      = true;
            _macro.variadic_name = one.substr(0,
                                              one.size() - 3);
        }
        else
        {
            // each character of a name
            for (std::size_t i = 0; i < one.size(); ++i)
            {
                const unsigned char c = static_cast<unsigned char>(one[i]);

                // not a letter, digit or underscore, or a digit first
                if ( ( (!std::isalnum(c)) &&
                       (one[i] != '_') ) ||
                     ( (i == 0) &&
                       (std::isdigit(c)) ) )
                {
                    _error = "'" + one + "' is not a parameter name";

                    return false;
                }
            }

            // named twice
            if (std::find(_macro.params.begin(),
                          _macro.params.end(),
                          one) != _macro.params.end())
            {
                _error = "the parameter '" + one + "' is named twice";

                return false;
            }

            _macro.params.push_back(one);
        }

        // the last parameter
        if (comma == std::string::npos)
        {
            break;
        }

        at = comma + 1;
    }

    _macro.function_like = true;

    return true;
}

/*
params_text
  Each parameter, a comma before each after the first; then the variadic part,
which DCMacro keeps apart from them: `...` for __VA_ARGS__, its name before
`...` otherwise.
*/
std::string
params_text(
    const DCMacro& _macro
)
{
    std::string out;

    // each name
    for (const std::string& each : _macro.params)
    {
        out += (out.empty() ? "" : ", ") + each;
    }

    // the variadic part
    if (_macro.variadic)
    {
        out += (out.empty() ? "" : ", ") +
               ((_macro.variadic_name == "__VA_ARGS__")
                    ? std::string("...")
                    : _macro.variadic_name + "...");
    }

    return out;
}

/*
type_text
  The DCType's name, as it is.
*/
std::string
type_text(
    const DCType& _type
)
{
    return _type.name;
}

/*
constant_value
  The value as a literal written with the suffix and in decimal or hex would be,
typed as C types that literal; a negative one is its magnitude's type, negated.
*/
DCValue
constant_value(
    DU64              _value,
    bool              _negative,
    bool              _decimal,
    DIntSuffix        _suffix,
    const DCSettings& _settings
)
{
    DCLiteral written;
    written.integer     = true;
    written.value       = _negative ? (DU64(0) - _value) : _value;
    written.base        = _decimal ? 10u : 16u;
    written.is_unsigned = ( (_suffix == DIntSuffix::u)   ||
                            (_suffix == DIntSuffix::ul)  ||
                            (_suffix == DIntSuffix::ull) );
    written.longs       = (_suffix == DIntSuffix::ull) ? 2
                        : (_suffix == DIntSuffix::ul)  ? 1
                                                       : 0;

    DCType      type;
    std::string problem;

    (void)literal_type(written,
                       _settings,
                       type,
                       problem);

    // (-N): N's type, negated
    return make_value(type,
                      _negative ? (DU64(0) - written.value)
                                : written.value);
}

/*
DCEnv::DCEnv
  The standard headers' and the compiler's macros run in when asked for, and
their names kept, so a lint can tell them from the sheet's own.
*/
DCEnv::DCEnv(
    const DCSettings& _settings,
    bool              _standard
)
    : m_settings(_settings)
{
    // no standard macros
    if (!_standard)
    {
        return;
    }

    std::vector<std::string> notes;

    (void)run_directives(*this,
                         standard_text(_settings),
                         notes);

    // each name they define
    for (const auto& each : m_macros)
    {
        m_standard.push_back(each.first);
    }

    return;
}

/*
DCEnv::settings
  The member, by reference.
*/
const DCSettings& DCEnv::settings() const
{
    return m_settings;
}

/*
DCEnv::define
  The body is scanned at the environment's level, and the definition
checked as a compiler checks one: what # may stand before, where ## may
not stand, and where __VA_ARGS__ and __VA_OPT__ belong.
*/
bool DCEnv::define(
    DCMacro      _macro,
    std::string& _error
)
{
    // no name, or defined
    if ( (_macro.name.empty()) ||
         (_macro.name == "defined") )
    {
        _error = "'" + _macro.name + "' cannot be defined";

        return false;
    }

    const DCLexed scanned = lex_c(_macro.body,
                                  m_settings.level,
                                  false);

    _macro.tokens.clear();

    // each token of the body
    for (const DCToken& each : scanned.tokens)
    {
        _macro.tokens.push_back(each);
    }

    const std::vector<DCToken>& body = _macro.tokens;

    // ## at either end
    if ( (!body.empty()) &&
         ( (body.front().is("##")) ||
           (body.back().is("##")) ) )
    {
        _error = "'##' cannot begin or end a macro's body";

        return false;
    }

    // each token
    for (std::size_t i = 0; i < body.size(); ++i)
    {
        const DCToken& each = body[i];

        // # in a function-like macro
        if ( (_macro.function_like) &&
             (each.is("#")) )
        {
            const bool param =
                ( (i + 1 < body.size())                      &&
                  (body[i + 1].kind == DCClass::identifier)  &&
                  ( (std::find(_macro.params.begin(),
                               _macro.params.end(),
                               body[i + 1].text) != _macro.params.end()) ||
                    ( (_macro.variadic) &&
                      ( (body[i + 1].text == _macro.variadic_name) ||
                        (body[i + 1].text == "__VA_OPT__") ) ) ) );

            // not before a parameter
            if (!param)
            {
                _error = "'#' is not followed by a parameter of " +
                         _macro.name;

                return false;
            }
        }

        // __VA_ARGS__ or __VA_OPT__ where they do not belong
        if ( ( (each.named("__VA_ARGS__")) ||
               (each.named("__VA_OPT__")) ) &&
             ( (!_macro.variadic) ||
               ( (each.text == "__VA_ARGS__") &&
                 (_macro.variadic_name != "__VA_ARGS__") ) ) )
        {
            _error = each.text + " belongs only in a variadic macro's body";

            return false;
        }
    }

    const std::string name = _macro.name;

    m_macros[name] = std::move(_macro);

    return true;
}

/*
DCEnv::undefine
  Removed from the table; a name it does not have changes nothing.
*/
bool DCEnv::undefine(
    const std::string& _name
)
{
    return (m_macros.erase(_name) > 0);
}

/*
DCEnv::find
  A lookup in the table.
*/
const DCMacro* DCEnv::find(
    const std::string& _name
) const
{
    const auto found = m_macros.find(_name);

    return (found == m_macros.end()) ? nullptr : &found->second;
}

/*
DCEnv::is_standard
  One of the names the constructor ran in.
*/
bool DCEnv::is_standard(
    const std::string& _name
) const
{
    return (std::find(m_standard.begin(),
                      m_standard.end(),
                      _name) !=
            m_standard.end());
}

/*
DCEnv::names
  Every name in the table, in its order.
*/
std::vector<std::string> DCEnv::names() const
{
    std::vector<std::string> out;

    // each name
    for (const auto& each : m_macros)
    {
        out.push_back(each.first);
    }

    return out;
}

/*
DCEnv::evaluate
  Lexed at the level, expanded, then evaluated over the scope's names; a lexing
error, or one the expansion meets, stops it there. The expansion is kept for the
result.
*/
DCResult DCEnv::evaluate(
    std::string_view _text,
    const DCScope&   _scope
) const
{
    DCResult      result;
    const DCLexed scanned = lex_c(_text,
                                  m_settings.level,
                                  false);

    // each lexing error
    for (const std::string& error : scanned.errors)
    {
        DCDiagnostic made;
        made.level   = DCLevel::error;
        made.problem = DCProblem::syntax;
        made.message = error;
        result.diagnostics.push_back(std::move(made));
    }

    // the text does not lex
    if (!scanned.errors.empty())
    {
        return result;
    }

    DExpander                expand_pass(*this,
                                         false,
                                         result.diagnostics);
    const std::vector<DXtok> expanded =
        expand_pass.run(as_xtoks(scanned.tokens));

    result.expansion = spelled_x(expanded);

    // an expansion that went wrong has said why
    if (result.first(DCLevel::error) != nullptr)
    {
        return result;
    }

    DEvaluator compute(m_settings,
                       _scope,
                       *this,
                       expand_pass,
                       false,
                       result);
    compute.run(expanded);

    return result;
}

/*
DCEnv::condition
  As evaluate, with #if's own rules: defined and the __has_ operators, and a
name nothing defines 0. The __has_ operators answered 0 without knowing, and are
listed as unknown.
*/
DCResult DCEnv::condition(
    std::string_view _text
) const
{
    DCResult      result;
    const DCLexed scanned = lex_c(_text,
                                  m_settings.level,
                                  false);
    const DCScope nothing;

    // the text does not lex
    if (!scanned.errors.empty())
    {
        DCDiagnostic made;
        made.level   = DCLevel::error;
        made.problem = DCProblem::syntax;
        made.message = scanned.errors.front();
        result.diagnostics.push_back(std::move(made));

        return result;
    }

    DExpander                expand_pass(*this,
                                         true,
                                         result.diagnostics);
    const std::vector<DXtok> expanded =
        expand_pass.run(as_xtoks(scanned.tokens));

    result.expansion = spelled_x(expanded);

    // the expansion went wrong
    if (result.first(DCLevel::error) != nullptr)
    {
        return result;
    }

    DEvaluator compute(m_settings,
                       nothing,
                       *this,
                       expand_pass,
                       true,
                       result);
    compute.run(expanded);

    // the __has_ operators answered 0 without knowing
    for (const std::string& each : expand_pass.tested)
    {
        // a __has_ operator
        if (each.compare(0,
                         6,
                         "__has_") == 0)
        {
            result.unknown.push_back(each);
        }
    }

    return result;
}

/*
DCEnv::expand
  Lexed and expanded, diagnostics dropped; the tokens spelled.
*/
std::string DCEnv::expand(
    std::string_view _text
) const
{
    std::vector<DCDiagnostic> ignored;
    const DCLexed             scanned = lex_c(_text,
                                              m_settings.level,
                                              false);
    DExpander                 expand_pass(*this,
                                          false,
                                          ignored);

    return spelled_x(expand_pass.run(as_xtoks(scanned.tokens)));
}

namespace
{

// DSay
//   type: a diagnostic said once, by its level, its problem and its message.
using DSay = std::function<void(DCLevel, DCProblem, const std::string&)>;

/**
 * @brief Notes a call in a body whose arguments do not match the macro it
 *        calls.
 *
 * @param[in] _body    the macro's body.
 * @param[in] _at      the call's name's index.
 * @param[in] _called  the macro called.
 * @param[in] _say     what notes are said through.
 *
 * A call in a body, its arguments counted against the macro it calls: the
 * commas outside nested parentheses, up to its own closing one. A call that
 * does not close in the body is not judged.
 */
void
call_note(
    const std::vector<DCToken>& _body,
    std::size_t                 _at,
    const DCMacro&              _called,
    const DSay&                 _say
)
{
    std::size_t count = 1;
    bool        empty = true;
    int         depth = 0;
    std::size_t j     = _at + 2;

    // to the call's closing parenthesis
    for (; j < _body.size(); ++j)
    {
        // a nested parenthesis
        if (_body[j].is("("))
        {
            ++depth;
        }
        else if (_body[j].is(")"))
        {
            // the call's own
            if (depth == 0)
            {
                break;
            }

            --depth;
        }
        else if ( (_body[j].is(",")) &&
                  (depth == 0) )
        {
            ++count;
        }

        empty = false;
    }

    // the call does not close in the body
    if (j == _body.size())
    {
        return;
    }

    const std::size_t named = _called.params.size();
    const std::size_t given = ( (empty) &&
                                (named == 0) ) ? 0
                                               : count;
    const bool        right = _called.variadic ? (given >= named)
                                               : (given == named);

    // the wrong number
    if (!right)
    {
        _say(DCLevel::warning,
             DCProblem::arguments,
             _called.name + " takes " +
                 (_called.variadic ? "at least " : "") +
                 format_dec(static_cast<DU64>(named)) +
                 ((named == 1) ? " argument" : " arguments") +
                 (named > 0 ? " (" + params_text(_called) + ")"
                            : std::string()) +
                 "; this body gives it " +
                 format_dec(static_cast<DU64>(given)));
    }

    return;
}

/**
 * @brief Notes an operator at the top of a body not wholly in parentheses.
 *
 * @param[in] _body  the macro's body.
 * @param[in] _name  the macro's name.
 * @param[in] _say   what notes are said through.
 *
 * An operator at the top of a body not wholly in parentheses binds to what
 * surrounds the macro where it is used: noted once, at the first.
 */
void
binding_note(
    const std::vector<DCToken>& _body,
    const std::string&          _name,
    const DSay&                 _say
)
{
    static const char* const binary[] = {
        "|", "&", "^", "+", "-", "*", "/", "%", "<<", ">>", "<", ">",
        "<=", ">=", "==", "!=", "&&", "||", "?" };
    bool                     whole    = ( (_body.size() >= 2)      &&
                                          (_body.front().is("("))  &&
                                          (_body.back().is(")")) );
    int                      depth    = 0;
    bool                     operand  = false;

    // each token: ( ... ) is whole unless its parenthesis closes before the
    // end
    for (std::size_t i = 0;
         ( (whole) &&
           (i < _body.size()) );
         ++i)
    {
        depth += _body[i].is("(") ? 1 : 0;
        depth -= _body[i].is(")") ? 1 : 0;
        whole  = ( (depth != 0) ||
                   (i + 1 == _body.size()) );
    }

    // wholly in parentheses
    if (whole)
    {
        return;
    }

    depth = 0;

    // each token
    for (const DCToken& each : _body)
    {
        // an opening parenthesis
        if (each.is("("))
        {
            ++depth;
            operand = false;

            continue;
        }

        // a closing one
        if (each.is(")"))
        {
            --depth;
            operand = true;

            continue;
        }

        bool is_binary = false;

        // each binary operator
        for (const char* op : binary)
        {
            is_binary = ( (is_binary) ||
                          (each.is(op)) );
        }

        // one at the top, after an operand
        if ( (depth == 0)  &&
             (operand)     &&
             (is_binary) )
        {
            _say(DCLevel::note,
                 DCProblem::style,
                 "the body is not in parentheses, so its '" + each.text +
                     "' binds to whatever surrounds " + _name +
                     " where it is used");

            return;
        }

        operand = ( (each.kind == DCClass::identifier)  ||
                    (each.kind == DCClass::number)      ||
                    (each.kind == DCClass::character) );
    }

    return;
}

}  // anonymous namespace

/*
DCEnv::lint
  What every invocation of a definition would meet, found without one: the
calls in its body counted against the macros they call, the names in
capitals nothing defines, and the operators that would bind to the
surroundings of an unparenthesized body.
*/
std::vector<DCDiagnostic> DCEnv::lint(
    const DCMacro& _macro,
    const DCScope& _scope
) const
{
    std::vector<DCDiagnostic>   out;
    const DCLexed               scanned = lex_c(_macro.body,
                                                m_settings.level,
                                                false);
    const std::vector<DCToken>& body    = scanned.tokens;
    std::set<std::string>       said;

    // is_param: whether a name is one of the definition's own
    auto is_param = [&_macro](const std::string& _name)
    {
        return ( (std::find(_macro.params.begin(),
                            _macro.params.end(),
                            _name) != _macro.params.end()) ||
                 ( (_macro.variadic) &&
                   ( (_name == _macro.variadic_name) ||
                     (_name == "__VA_OPT__") ) ) );
    };

    // add: a diagnostic, once
    const DSay add = [&out, &said](DCLevel            _level,
                                   DCProblem          _problem,
                                   const std::string& _message)
    {
        // said already
        if (!said.insert(_message).second)
        {
            return;
        }

        DCDiagnostic made;
        made.level   = _level;
        made.problem = _problem;
        made.message = _message;
        out.push_back(std::move(made));

        return;
    };

    std::vector<std::string> candidates = names();

    candidates.insert(candidates.end(),
                      _scope.names.begin(),
                      _scope.names.end());

    // each token
    for (std::size_t i = 0; i < body.size(); ++i)
    {
        const DCToken& each = body[i];

        // not a name, or a parameter
        if ( (each.kind != DCClass::identifier) ||
             (is_param(each.text)) )
        {
            continue;
        }

        const DCMacro* called = find(each.text);

        // a call: its arguments counted
        if ( (called != nullptr)      &&
             (called->function_like)  &&
             (i + 1 < body.size())    &&
             (body[i + 1].is("(")) )
        {
            call_note(body,
                      i,
                      *called,
                      add);

            continue;
        }

        // a macro, not written as one, or a name the scope has
        if ( (called != nullptr)             ||
             (!looks_like_macro(each.text))  ||
             (std::find(_scope.names.begin(),
                        _scope.names.end(),
                        each.text) != _scope.names.end()) )
        {
            continue;
        }

        add(DCLevel::warning,
            DCProblem::undefined_name,
            undefined_message(each.text,
                              candidates));
    }

    binding_note(body,
                 _macro.name,
                 add);

    return out;
}


//==============================================================================
// 7.  DIRECTIVES
//==============================================================================

/*
DCBranches::DCBranches
  Keeps the environment the conditions are evaluated in.
*/
DCBranches::DCBranches(
    const DCEnv& _env
)
    : m_env(_env)
{}

/*
DCBranches::live
  True outside every conditional, else as its innermost branch.
*/
bool DCBranches::live() const
{
    return ( (m_stack.empty()) ||
             ( (m_stack.back().outer) &&
               (m_stack.back().taken) ) );
}

/*
DCBranches::depth
  The conditionals open.
*/
std::size_t DCBranches::depth() const
{
    return m_stack.size();
}

/*
DCBranches::m_decide
  An #if's or #elif's condition: true, false, or - resting on a name
nothing defines - assumed true and noted.
*/
bool DCBranches::m_decide(
    const std::vector<DCToken>& _line,
    int                         _number,
    std::vector<std::string>&   _notes
) const
{
    std::vector<DCToken> rest(_line.begin() + 1,
                              _line.end());
    const std::string text   = spelled(rest);
    const DCResult    result = m_env.condition(text);
    const std::string where  = "line " + std::to_string(_number) + ": ";

    // the condition does not evaluate
    if (result.first(DCLevel::error) != nullptr)
    {
        _notes.push_back(where + "#" + _line[0].text + " " + text + ": " +
                         result.first(DCLevel::error)->text() +
                         "; the branch is skipped");

        return false;
    }

    // each name it rests on that nothing defines
    for (const std::string& name : result.unknown)
    {
        // not one the implementation keeps
        if (!is_reserved_name(name))
        {
            _notes.push_back(where + "#" + _line[0].text + " " + text +
                             " rests on " + name + ", which nothing here "
                             "defines; the branch is read as taken");

            return true;
        }
    }

    return ( (result.ok) &&
             (result.value.bits != 0) );
}

/*
DCBranches::feed
  A frame for each #if, #ifdef or #ifndef, live only inside a live one; #elif
and its kin, #else and #endif move the top frame along, a branch taken at most
once. A directive with no #if is noted, and passed over.
  Long on purpose: a state machine, a case for each directive.
*/
bool DCBranches::feed(
    const std::vector<DCToken>& _line,
    int                         _number,
    std::vector<std::string>&   _notes
)
{
    // an empty line
    if (_line.empty())
    {
        return false;
    }

    const std::string& kind  = _line[0].text;
    const std::string  where = "line " + std::to_string(_number) + ": ";

    // #if, #ifdef or #ifndef
    if ( (kind == "if")     ||
         (kind == "ifdef")  ||
         (kind == "ifndef") )
    {
        DFrame made;
        made.outer = live();

        // inside a live branch
        if (made.outer)
        {
            // a condition, or a name
            if (kind == "if")
            {
                made.taken = m_decide(_line,
                                      _number,
                                      _notes);
            }
            else
            {
                const bool known = ( (_line.size() > 1) &&
                                     (m_env.find(_line[1].text) != nullptr) );

                made.taken = (kind == "ifdef") ? known : !known;
            }
        }

        made.done = made.taken;
        m_stack.push_back(made);

        return true;
    }

    // #elif and its kin
    if ( (kind == "elif")     ||
         (kind == "elifdef")  ||
         (kind == "elifndef") )
    {
        // no #if
        if (m_stack.empty())
        {
            _notes.push_back(where + "#" + kind + " without #if");

            return true;
        }

        DFrame&    top   = m_stack.back();
        const bool ready = ( (top.outer) &&
                             (!top.done) );
        bool       taken = false;

        // no branch of it taken yet
        if (ready)
        {
            // a condition, or a name
            if (kind == "elif")
            {
                taken = m_decide(_line,
                                 _number,
                                 _notes);
            }
            else
            {
                const bool known = ( (_line.size() > 1) &&
                                     (m_env.find(_line[1].text) != nullptr) );

                taken = (kind == "elifdef") ? known : !known;
            }
        }

        top.taken = taken;
        top.done  = ( (top.done) ||
                      (taken) );

        return true;
    }

    // #else
    if (kind == "else")
    {
        // no #if
        if (m_stack.empty())
        {
            _notes.push_back(where + "#else without #if");

            return true;
        }

        DFrame& top = m_stack.back();

        top.taken = ( (top.outer) &&
                      (!top.done) );
        top.done  = true;

        return true;
    }

    // #endif
    if (kind == "endif")
    {
        // no #if
        if (m_stack.empty())
        {
            _notes.push_back(where + "#endif without #if");
        }
        else
        {
            m_stack.pop_back();
        }

        return true;
    }

    return false;
}

/*
read_define
  The name is the token after `define`. A `(` without C_LEADING_SPACE opens the
parameter list, read up to its `)`, and the body begins after that; otherwise
right after the name.
*/
bool
read_define(
    const std::vector<DCToken>& _line,
    DCMacro&                    _macro,
    std::size_t&                _body,
    std::string&                _error
)
{
    // no name
    if ( (_line.size() < 2) ||
         (_line[1].kind != DCClass::identifier) )
    {
        _error = "#define needs a name";

        return false;
    }

    _macro.name = _line[1].text;
    _body       = 2;

    // a ( touching the name: function-like
    if ( (_line.size() > 2)  &&
         (_line[2].is("("))  &&
         (!_line[2].has(C_LEADING_SPACE)) )
    {
        std::string params;
        std::size_t k = 3;

        // to the closing parenthesis
        for (; k < _line.size(); ++k)
        {
            // it
            if (_line[k].is(")"))
            {
                break;
            }

            // a comment
            if (_line[k].kind == DCClass::comment)
            {
                continue;
            }

            params += _line[k].text;
        }

        // it never closes
        if (k == _line.size())
        {
            _error = _macro.name + ": its parameters never close";

            return false;
        }

        // the parameters do not read
        if (!read_params(params,
                         _macro,
                         _error))
        {
            _error = _macro.name + ": " + _error;

            return false;
        }

        _body = k + 1;
    }

    // the body: its tokens' spelling, comments aside
    std::vector<DCToken> rest;

    // each token of the body
    for (std::size_t k = _body; k < _line.size(); ++k)
    {
        // not a comment
        if (_line[k].kind != DCClass::comment)
        {
            rest.push_back(_line[k]);
        }
    }

    // the body's first token: no space before it
    if (!rest.empty())
    {
        rest.front().flags &= ~C_LEADING_SPACE;
    }

    _macro.body = spelled(rest);

    return true;
}

/*
directive_lines
  A text's directives: for each `#` that starts a line, the tokens of the
same directive after it, and the line it is on.
*/
std::vector<std::pair<int, std::vector<DCToken>>>
directive_lines(
    const std::vector<DCToken>& _tokens
)
{
    std::vector<std::pair<int, std::vector<DCToken>>> out;

    // each token
    for (std::size_t i = 0; i < _tokens.size(); ++i)
    {
        const DCToken& hash = _tokens[i];

        // not a # that begins a directive
        if ( (!hash.is("#"))            ||
             (!hash.has(C_LINE_START))  ||
             (!hash.has(C_IN_DIRECTIVE)) )
        {
            continue;
        }

        std::vector<DCToken> line;
        std::size_t          j = i + 1;

        // the directive's tokens
        for (; j < _tokens.size(); ++j)
        {
            // out of the directive, or another directive
            if ( (!_tokens[j].has(C_IN_DIRECTIVE)) ||
                 ( (_tokens[j].is("#")) &&
                   (_tokens[j].has(C_LINE_START)) ) )
            {
                break;
            }

            line.push_back(_tokens[j]);
        }

        out.emplace_back(hash.line,
                         std::move(line));
        i = j - 1;
    }

    return out;
}

/*
run_directives
  Conditionals are followed whatever else is skipped, so their nesting is
right; #define and #undef act only in a branch taken. Everything else in
the text is passed over.
*/
int
run_directives(
    DCEnv&                    _env,
    std::string_view          _text,
    std::vector<std::string>& _notes
)
{
    const DCLexed scanned = lex_c(_text,
                                  _env.settings().level,
                                  false);
    DCBranches    branches(_env);
    int           defined = 0;

    // each lexing error
    for (const std::string& error : scanned.errors)
    {
        _notes.push_back("line " + error);
    }

    // each directive
    for (const auto& entry : directive_lines(scanned.tokens))
    {
        const int                   number = entry.first;
        const std::vector<DCToken>& line   = entry.second;

        // empty, a conditional, or in a branch not taken
        if ( (line.empty())           ||
             (branches.feed(line,
                            number,
                            _notes))  ||
             (!branches.live()) )
        {
            continue;
        }

        // #undef
        if (line[0].text == "undef")
        {
            // a name
            if (line.size() > 1)
            {
                (void)_env.undefine(line[1].text);
            }

            continue;
        }

        // anything but #define
        if (line[0].text != "define")
        {
            continue;
        }

        DCMacro     made;
        std::size_t body = 0;
        std::string error;

        made.origin = "line " + std::to_string(number);

        // a definition that does not read, or is refused
        if ( (!read_define(line,
                           made,
                           body,
                           error)) ||
             (!_env.define(made,
                           error)) )
        {
            _notes.push_back("line " + std::to_string(number) + ": " + error);

            continue;
        }

        ++defined;
    }

    // an #if left open
    if (branches.depth() > 0)
    {
        _notes.push_back(format_dec(static_cast<DU64>(branches.depth())) +
                         " #if without #endif");
    }

    return defined;
}

/*
suggest
  Names compared a word at a time by distance; the nearest one or two, past a
bound that keeps names unrelated out. A name that differs only in case is nearer
still.
*/
std::vector<std::string>
suggest(
    const std::string&              _name,
    const std::vector<std::string>& _candidates
)
{
    const std::vector<std::string> words = words_of(_name);
    double                         best  = 1.15;
    std::vector<std::string>       out;

    // no words
    if (words.empty())
    {
        return out;
    }

    // each candidate
    for (const std::string& each : _candidates)
    {
        // the name itself
        if (each == _name)
        {
            continue;
        }

        double cost = distance(words,
                               words_of(each));

        // a name that differs only in case is nearer still
        if (cost == 0.0)
        {
            cost = 0.1;
        }

        // nearer than any before
        if (cost < best - 1e-9)
        {
            best = cost;
            out.assign(1,
                       each);
        }
        else if ( (cost <= best + 1e-9)  &&
                  (!out.empty())         &&
                  (std::find(out.begin(),
                             out.end(),
                             each) == out.end()) )
        {
            out.push_back(each);
        }
    }

    // more than two as near
    if (out.size() > 2)
    {
        out.resize(2);
    }

    return out;
}

}  // namespace bitwisedom


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
