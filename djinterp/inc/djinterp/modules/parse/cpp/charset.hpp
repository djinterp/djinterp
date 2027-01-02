/*******************************************************************************
* djinterp [parse]                                                   charset.hpp
*
*   The C++ face of the character class declared in charset.h.
*   `DCharset` derives from dj_parse_charset, adds no data member, and is
* asserted layout-identical and trivially copyable - so it is passed to a C
* entry point by slicing to its base, stored in a pool as its own 32 bytes, and
* compared with memcmp, all at no cost.
*
*   Membership and the two single-value mutators are constexpr, which is what
* lets a class be built and queried at compile time - the first piece of the
* compile-time-parser door that the POD instruction opens the rest of.
*
* HOW TO USE
* ----------
*   Build a DCharset - at compile time where its constexpr members are used -
* and test, add and remove bytes through its members; pass it to a C entry point
* as the dj_parse_charset it is.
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
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/parse/cpp/charset.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2027.01.01
*******************************************************************************/

#ifndef DJINTERP_PARSE_CHARSET_HPP
#define DJINTERP_PARSE_CHARSET_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <type_traits>  // std::is_standard_layout
// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/charset.h"             // the C type this layer faces
#include "./substrate.hpp"            // NS_PARSE, without parse.hpp
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t,
                                                       // uint32_t


NS_DJINTERP
NS_PARSE

// DCharset
//   struct: a set of byte values, as 256 bits.  Adds constructors and named
// operations to dj_parse_charset and nothing else.
struct DCharset : dj_parse_charset
{
    // DCharset
    //   constructor: the empty set.
    constexpr DCharset() noexcept
        : dj_parse_charset{}
    {}

    // DCharset
    //   constructor: adopts a C set unchanged.
    constexpr DCharset(
        const dj_parse_charset& _set
    ) noexcept
        : dj_parse_charset(_set)
    {}

    // of
    //   function: the set a class notation body denotes - the text between
    // the brackets, with `^` negating and `a-z` forming a range.  Returns the
    // empty set on a malformed spec, which a frontend should have diagnosed
    // before reaching here.
    static
    DCharset of(
        const char* _spec
    ) noexcept
    {
        DCharset built;

        if (d_parse_charset_parse(&built, _spec) != 0)
        {
            d_parse_charset_clear(&built);
        }

        return built;
    }

    // range
    //   function: the set of one inclusive range of byte values.
    static
    DCharset range(
        unsigned char _low,
        unsigned char _high
    ) noexcept
    {
        DCharset built;

        d_parse_charset_add_range(&built, _low, _high);

        return built;
    }

    // test
    //   accessor: whether a byte value is in the set.
    constexpr
    bool test(
        unsigned char _value
    ) const noexcept
    {
        return ((bits[_value >> 3] >> (_value & 7u)) & 1u) != 0u;
    }

    // add
    //   function: adds a byte value.
    D_CONSTEXPR_CPP14
    DCharset& add(
        unsigned char _value
    ) noexcept
    {
        bits[_value >> 3] |= static_cast<re_std::uint8_t>(1u << (_value & 7u));

        return *this;
    }

    // remove
    //   function: removes a byte value.
    D_CONSTEXPR_CPP14
    DCharset& remove(
        unsigned char _value
    ) noexcept
    {
        bits[_value >> 3] &=
            static_cast<re_std::uint8_t>(~(1u << (_value & 7u)));

        return *this;
    }

    // add_range
    //   function: adds an inclusive range of byte values.
    DCharset& add_range(
        unsigned char _low,
        unsigned char _high
    ) noexcept
    {
        d_parse_charset_add_range(this, _low, _high);

        return *this;
    }

    // negate
    //   function: replaces the set with its complement.
    DCharset& negate() noexcept
    {
        d_parse_charset_negate(this);

        return *this;
    }

    // unite
    //   function: adds every member of another set.
    DCharset& unite(
        const dj_parse_charset& _other
    ) noexcept
    {
        d_parse_charset_unite(this, &_other);

        return *this;
    }

    // intersect
    //   function: removes every value not also in another set.
    DCharset& intersect(
        const dj_parse_charset& _other
    ) noexcept
    {
        d_parse_charset_intersect(this, &_other);

        return *this;
    }

    // subtract
    //   function: removes every value that is in another set.
    DCharset& subtract(
        const dj_parse_charset& _other
    ) noexcept
    {
        d_parse_charset_subtract(this, &_other);

        return *this;
    }

    // count
    //   accessor: how many byte values are members.  Density, for choosing an
    // encoding.
    re_std::uint32_t count() const noexcept
    {
        return d_parse_charset_count(this);
    }

    // contiguous
    //   accessor: whether the set is exactly one non-empty run, and which.
    // A set that passes compiles to two compares instead of a table load.
    bool contiguous(
        unsigned char* _low  = nullptr,
        unsigned char* _high = nullptr
    ) const noexcept
    {
        return (d_parse_charset_range(this, _low, _high) != 0);
    }

    // disjoint
    //   accessor: whether this set shares no member with another.  The cheap
    // sufficient condition for compiling an ordered choice as a dispatch.
    bool disjoint(
        const dj_parse_charset& _other
    ) const noexcept
    {
        return (d_parse_charset_disjoint(this, &_other) != 0);
    }

    // render
    //   function: writes the canonical class notation into a caller buffer.
    std::size_t render(
        char*       _out,
        std::size_t _size
    ) const noexcept
    {
        return d_parse_charset_render(this, _out, _size);
    }

    // operator==
    //   function: whether two sets have the same members.
    bool operator==(
        const dj_parse_charset& _other
    ) const noexcept
    {
        return (d_parse_charset_equal(this, &_other) != 0);
    }

    // operator!=
    //   function: the negation of operator==.
    bool operator!=(
        const dj_parse_charset& _other
    ) const noexcept
    {
        return !(*this == _other);
    }
};

//   The claim this header makes is that its type costs nothing over the C one.
// These assertions are that claim, checked.
D_STATIC_ASSERT(sizeof(DCharset) == sizeof(dj_parse_charset),
                "parse::charset must add no data member");
D_STATIC_ASSERT(alignof(DCharset) == alignof(dj_parse_charset),
                "parse::charset must add no data member");
D_STATIC_ASSERT(std::is_standard_layout<DCharset>::value,
                "parse::charset must remain standard-layout");
D_STATIC_ASSERT(std::is_trivially_copyable<DCharset>::value,
                "parse::charset must remain trivially copyable, since a pool "
                "stores it as its own bytes");

NS_END  // parse
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_PARSE_CHARSET_HPP
