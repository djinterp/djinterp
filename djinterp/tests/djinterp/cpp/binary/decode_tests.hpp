/*******************************************************************************
* djinterp [binary]                                             decode_tests.hpp
*
*   Declarations, fixtures, and the per-suite assertion macro for the decode.hpp
* unit tests.  decode.hpp owns the reader over a bit string (DByteReader), the
* partial-result type a decode yields (DDecodeResult, with decode_success /
* decode_failure), the member-decode customization surface, the leaf element
* decoder dec_tau (decode) for the built-in families, and the leaf-decodability
* trait (is_leaf_decodable).  Every tests_* predicate here is authored flat in
* djinterp::testing, returns true iff all its checks passed, and is referenced
* by address from the runner spec.
*
*   The section .cpp files that DEFINE these predicates mirror decode.hpp's own
* section structure, with a round-trip section that pairs decode against encode:
*     decode_tests_reader.cpp        - 2.        DByteReader + get_uint_be
*     decode_tests_result.cpp        - 3, 4.     DDecodeResult + member probe
*     decode_tests_leaves.cpp        - 5, 6.     leaf readers + dec_tau families
*     decode_tests_roundtrip.cpp     - the encode <-> decode identity (adds
*     encode.hpp) decode_tests_decodability.cpp  - 7.        is_leaf_decodable
*     (+ _v)
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/binary/decode_tests.hpp
* link(s):   TBA
* author(s): unit-test generator                             created: 2026.07.17
*                                                            revised: 2026.12.29
*******************************************************************************/

#ifndef DJINTERP_BINARY_DECODE_TESTS_
#define DJINTERP_BINARY_DECODE_TESTS_ 1

// std
#include <cstddef>  // std::size_t
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
// re_std
#include "../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // uintN_t, intN_t
// DTest, in the runner's spec-provider face; the module under test, otherwise
#ifdef DTEST_SPEC_MODE
#include <djinterp/modules/test/cpp/test_defaults.hpp>  // DTest's C++ face
#endif  // DTEST_SPEC_MODE
#ifndef DTEST_SPEC_MODE
#include "../../../../inc/djinterp/cpp/binary/decode.hpp"  // under test
#endif  // !DTEST_SPEC_MODE


// D_DE_CHECK
//   macro: fail the current test - return false from the enclosing predicate -
// unless the condition holds.  Variadic so a condition may contain top-level
// commas (template argument lists, brace-init).  Unique letters (DE) so
// co-compiled suites never collide on the macro name.
#define D_DE_CHECK(...)                                                       \
    do                                                                        \
    {                                                                         \
        if (!(__VA_ARGS__))                                                   \
        {                                                                     \
            return false;                                                     \
        }                                                                     \
    } while (0)

// the name ::djinterp::test exists in both faces for the dt alias below
// (test_defaults.hpp declares it in the spec face; this reopens it)
NS_DJINTERP
NS_TEST

NS_END  // test
NS_END  // djinterp

NS_DJINTERP
NS_TESTING

#ifndef DTEST_SPEC_MODE   // fixtures: normal face only
// ===========================================================================
// Fixtures
// ===========================================================================

// DRtLeaf
//   type: a custom leaf carrying BOTH surfaces - a member encode_into and a
// static decode - so it exercises the member decode path and the
// encode<->decode round trip.  Both surfaces move a 4-byte big-endian payload
// by hand (no dependency on encode.hpp), so the fixture is self-contained in
// every section.
struct DRtLeaf
{
    re_std::uint32_t m_payload;

    DRtLeaf()
        : m_payload(0)
    {}

    explicit
    DRtLeaf(
        re_std::uint32_t _p
    )
        : m_payload(_p)
    {}

    template<typename _Sink>
    void encode_into(
        _Sink& _sink
    ) const
    {
        _sink.push_back(static_cast<DByte>((m_payload >> 24) & 0xFFu));
        _sink.push_back(static_cast<DByte>((m_payload >> 16) & 0xFFu));
        _sink.push_back(static_cast<DByte>((m_payload >>  8) & 0xFFu));
        _sink.push_back(static_cast<DByte>((m_payload >>  0) & 0xFFu));

        return;
    }

    static
    DDecodeResult<DRtLeaf> decode(
        DByteReader& _reader
    )
    {
        DByte _b[4] = {0, 0, 0, 0};

        if (!_reader.take(_b,
                          4))
        {
            return decode_failure<DRtLeaf>();
        }

        const re_std::uint32_t _v =
            ( static_cast<re_std::uint32_t>(_b[0]) << 24 )
          | ( static_cast<re_std::uint32_t>(_b[1]) << 16 )
          | ( static_cast<re_std::uint32_t>(_b[2]) <<  8 )
          | ( static_cast<re_std::uint32_t>(_b[3]) <<  0 );

        return decode_success(DRtLeaf(_v));
    }
};

// DDecNoDecode
//   type: a plain aggregate with no static decode and matching no built-in leaf
// family - the negative fixture for has_member_decode / is_leaf_decodable.
struct DDecNoDecode
{
    int m_unrelated;
};

// DDecWrongDecode
//   type: a type with a static decode of the WRONG return type.  The member
// probe finds the name but the return type is not
// DDecodeResult<DDecWrongDecode>, so has_member_decode must report false - the
// negative that exercises the return-type check, not merely the name check.
struct DDecWrongDecode
{
    static
    bool decode(
        DByteReader&
    )
    {
        return true;
    }
};

// DDecEnumI32 / DDecEnumU16
//   type: enumerations with fixed underlying types, so a decoded byte field
// maps back to a deterministic enumerator across platforms.
enum class DDecEnumI32 : re_std::int32_t
{
    value = -123456
};

enum class DDecEnumU16 : re_std::uint16_t
{
    value = 0x1234
};

#endif  // !DTEST_SPEC_MODE

// ===========================================================================
// Declarations  (grouped by the section of decode.hpp they exercise)
// ===========================================================================

// 2.   DByteReader (construction, observation, consumption) + get_uint_be
bool
tests_decode_reader_construction();

bool
tests_decode_reader_take();

bool
tests_decode_reader_sticky_bad();

bool
tests_decode_get_uint_be();

// 3.   DDecodeResult + decode_success / decode_failure
// 4.   member-decode detection (has_member_decode)
bool
tests_decode_result_type();

bool
tests_decode_success_failure();

bool
tests_decode_has_member_decode();

// 5.   fixed-width readers  /  6. dec_tau leaf families
bool
tests_decode_bool();

bool
tests_decode_unsigned_integrals();

bool
tests_decode_signed_integrals();

bool
tests_decode_enums();

bool
tests_decode_floating();

bool
tests_decode_member_surface();

bool
tests_decode_failure_paths();

bool
tests_decode_byte_string_convenience();

// round trip: encode.hpp <-> decode.hpp (identity through the medium)
bool
tests_decode_roundtrip_integrals();

bool
tests_decode_roundtrip_floating();

bool
tests_decode_roundtrip_bool_enum();

bool
tests_decode_roundtrip_member();

// 7.   leaf-decodability trait (is_leaf_decodable + _v)
bool
tests_decode_is_leaf_decodable();

bool
tests_decode_is_leaf_decodable_v();

// ===========================================================================
// SPEC PROVIDER   (spec face - the runner hands this to run_module)
// ===========================================================================
#ifdef DTEST_SPEC_MODE
inline
::djinterp::test::DModuleSpec
decode_spec()
{
    namespace dt = ::djinterp::test;
    namespace tk = ::djinterp::testing;

    return dt::DModuleSpec{
        "decode",
        "Unit tests for decode.hpp - the fixed big-endian leaf decoder "
        "dec_tau: the "
        "byte_reader cursor with its sticky-bad underflow discipline, "
        "decode_result "
        "and its success / failure factories, the has_member_decode trait with "
        "its "
        "exact-return-type requirement, the five leaf families, the "
        "byte_string "
        "convenience, the encode/decode round trip, and the is_leaf_decodable "
        "surface.",
        {
            // - 1. the reader
            //   ------------------------------------------------------
            dt::DBlockSpec{
                "reader",
                "byte_reader: construction from the three sources, take() with "
                "its "
                "sticky-bad underflow rule and always-succeeding zero-length "
                "take, and "
                "the internal get_uint_be width guard.",
                {
                    { "tests_decode_reader_construction",
                      "a reader is constructible default, from a (pointer, "
                      "size) pair, and from a "
                      "byte_string, reporting the right remaining count",
                      &tk::tests_decode_reader_construction },
                    { "tests_decode_reader_take",
                      "take() copies out the requested bytes, advances the "
                      "cursor, and a zero-length "
                      "take always succeeds while the reader is good",
                      &tk::tests_decode_reader_take },
                    { "tests_decode_reader_sticky_bad",
                      "an underflowing take fails and leaves the reader "
                      "permanently bad - subsequent "
                      "takes fail even when they would fit",
                      &tk::tests_decode_reader_sticky_bad },
                    { "tests_decode_get_uint_be",
                      "the internal get_uint_be reassembles a big-endian "
                      "fixed-width value, and a "
                      "width beyond eight is refused without consuming input",
                      &tk::tests_decode_get_uint_be },
                } },

            // - 2. the result type
            //   ------------------------------------------------
            dt::DBlockSpec{
                "result",
                "decode_result<T> and its factories, and the has_member_decode "
                "trait "
                "with its exact decode_result return-type requirement.",
                {
                    { "tests_decode_result_type",
                      "decode_result carries an ok flag beside a value, "
                      "default-constructing to the "
                      "not-ok state",
                      &tk::tests_decode_result_type },
                    { "tests_decode_success_failure",
                      "decode_success wraps a value with ok = true and "
                      "decode_failure yields ok = "
                      "false",
                      &tk::tests_decode_success_failure },
                    { "tests_decode_has_member_decode",
                      "has_member_decode is true only for a static T::decode "
                      "returning exactly "
                      "decode_result<T> - a wrong return type reads as false",
                      &tk::tests_decode_has_member_decode },
                } },

            // - 3. the leaf families
            //   ---------------------------------------------
            dt::DBlockSpec{ "leaves",
                            "The five leaf families dec_tau reads (member, "
                            "bool, integral, enum, "
                            "floating), their failure paths on underflow, and "
                            "the whole-buffer "
                            "byte_string convenience.",
                            {
                                { "tests_decode_bool",
                                  "a bool reads from one byte, any non-zero "
                                  "decoding to true",
                                  &tk::tests_decode_bool },
                                { "tests_decode_unsigned_integrals",
                                  "unsigned integrals read big-endian at their "
                                  "fixed width across 8/16/32/64 bits",
                                  &tk::tests_decode_unsigned_integrals },
                                { "tests_decode_signed_integrals",
                                  "signed integrals read as fixed-width "
                                  "big-endian two's-complement, including the "
                                  "negative extremes",
                                  &tk::tests_decode_signed_integrals },
                                { "tests_decode_enums",
                                  "an enum reads through its fixed underlying "
                                  "integer",
                                  &tk::tests_decode_enums },
                                { "tests_decode_floating",
                                  "float and double read from their 4- and "
                                  "8-byte big-endian IEEE-754 fields",
                                  &tk::tests_decode_floating },
                                { "tests_decode_member_surface",
                                  "a type with a static decode is read through "
                                  "that member, which owns its byte "
                                  "layout",
                                  &tk::tests_decode_member_surface },
                                { "tests_decode_failure_paths",
                                  "each family fails with ok = false and a bad "
                                  "reader when the input underflows",
                                  &tk::tests_decode_failure_paths },
                                { "tests_decode_byte_string_convenience",
                                  "decode over a whole byte_string reads the "
                                  "leading leaf and reports success or "
                                  "failure",
                                  &tk::tests_decode_byte_string_convenience },
                            } },

            // - 4. the round trip
            //   -------------------------------------------------
            dt::DBlockSpec{ "roundtrip",
                            "The encode/decode identity: a value encoded by "
                            "enc_tau and read back "
                            "by dec_tau recovers itself, across every leaf "
                            "family.",
                            {
                                { "tests_decode_roundtrip_integrals",
                                  "integral values (signed / unsigned, several "
                                  "widths, boundaries) survive an "
                                  "encode-then-decode round trip",
                                  &tk::tests_decode_roundtrip_integrals },
                                { "tests_decode_roundtrip_floating",
                                  "float and double values survive the round "
                                  "trip bit-for-bit",
                                  &tk::tests_decode_roundtrip_floating },
                                { "tests_decode_roundtrip_bool_enum",
                                  "bool and enum values survive the round trip",
                                  &tk::tests_decode_roundtrip_bool_enum },
                                { "tests_decode_roundtrip_member",
                                  "a custom type with member encode_into and "
                                  "static decode survives the round "
                                  "trip through its own layout",
                                  &tk::tests_decode_roundtrip_member },
                            } },

            // - 5. leaf-decodability trait
            //   -----------------------------------------
            dt::DBlockSpec{ "decodability",
                            "is_leaf_decodable: the trait (and its _v "
                            "companion) recognising the "
                            "types dec_tau can decode.",
                            {
                                { "tests_decode_is_leaf_decodable",
                                  "is_leaf_decodable is true for every leaf "
                                  "family and false for an undecodable "
                                  "type",
                                  &tk::tests_decode_is_leaf_decodable },
                                { "tests_decode_is_leaf_decodable_v",
                                  "the is_leaf_decodable_v variable template "
                                  "mirrors the trait's value",
                                  &tk::tests_decode_is_leaf_decodable_v },
                            } },
        }
    };
}
#endif  // DTEST_SPEC_MODE

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_BINARY_DECODE_TESTS_
