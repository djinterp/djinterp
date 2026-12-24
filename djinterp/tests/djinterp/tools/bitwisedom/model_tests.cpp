/*******************************************************************************
* djinterp [tools]                                               model_tests.cpp
*
* The model's suite: bits, expressions, sheets, resolution, operations, the
* generator, files and history, and the C environment and importer - and
* the order a sheet's rows are shown in, what each cell of the grid shows,
* where the grid's probe and usage rows are, and what the preprocessor
* cannot read in a definition file; then the edits the window and the
* command line share, the settings by path and by a file's, and the
* self-test.
*   The suite is a module of DTest's C face: a table of sections, each a
* test that checks one thing, every check recorded with its file and line
* and named by what it checks, and a main that hands the module to
* d_test_run_modules, so the command line is DTest's. The count is the same
* at every level, and a run that reports another count fails in CTest.
*
*
* requires:  C++17 <--> C++23
* path:      /tests/djinterp/tools/bitwisedom/model_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.23
*******************************************************************************/
// std
#include <cmath>    // std::fabs
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// bitwisedom
#include "../../../../inc/djinterp/tools/bitwisedom/bits.hpp"      // masks,
                                                                   // encodings,
                                                                   // parsing
#include "../../../../inc/djinterp/tools/bitwisedom/cenv.hpp"  // DCEnv,
                                                               // run_directives
#include "../../../../inc/djinterp/tools/bitwisedom/cimport.hpp"  // import_code, merge_rows
#include "../../../../inc/djinterp/tools/bitwisedom/cimport_options.hpp"  // DImportOptions
#include "../../../../inc/djinterp/tools/bitwisedom/codegen.hpp"   // generate
#include "../../../../inc/djinterp/tools/bitwisedom/edit.hpp"  // try_insert,
                                                               // try_change
#include "../../../../inc/djinterp/tools/bitwisedom/examples.hpp"  // make_example
#include "../../../../inc/djinterp/tools/bitwisedom/exchange.hpp"  // read_json_sheet, write_export
#include "../../../../inc/djinterp/tools/bitwisedom/expr.hpp"  // parse_expression, evaluate
#include "../../../../inc/djinterp/tools/bitwisedom/history.hpp"   // DHistory
#include "../../../../inc/djinterp/tools/bitwisedom/json.hpp"      // parse_json
#include "../../../../inc/djinterp/tools/bitwisedom/ops.hpp"       // apply_op,
                                                                   // preview_op
#include "../../../../inc/djinterp/tools/bitwisedom/persist.hpp"  // save_sheet,
                                                                  // load_sheet
#include "../../../../inc/djinterp/tools/bitwisedom/rename.hpp"    // rename_row
#include "../../../../inc/djinterp/tools/bitwisedom/resolve.hpp"   // resolve
#include "../../../../inc/djinterp/tools/bitwisedom/selftest.hpp"  // self_test
#include "../../../../inc/djinterp/tools/bitwisedom/settings.hpp"  // sheet_settings
// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face


namespace
{

using namespace ::bitwisedom;

// the code attached to the request of 2026.10.09
#include "./attachment.inc"  // the code attached, as text


//==============================================================================
// 1.  HELPERS
//==============================================================================

// dj_internal_held
//   variable: whether every check of the running section has held.
bool dj_internal_held = true;

/**
 * @brief Counts a check in the running section's verdict.
 *
 * @param[in] _held  whether the check held, as DTest recorded it.
 * @return `_held`.
 */
bool
checked(
    bool _held
)
{
    dj_internal_held = ( (dj_internal_held) &&
                         (_held) );

    return _held;
}

/**
 * @brief Runs a section as a test of DTest's C face.
 *
 * @return whether every check of the section held.
 *
 * Its verdict is cleared, the section run, and the verdict returned; DTest
 * has each failed check already, with its file and line.
 */
template<void (*Section)()>
bool
section()
{
    dj_internal_held = true;
    Section();

    return dj_internal_held;
}

// D_BM_CHECK
//   macro: records whether _held holds, as a check named _what of the
// running section, with its file and line, and goes on either way: a failed
// one fails the section. Evaluates _held once; its value is the verdict.
#define D_BM_CHECK(_held, _what)                                              \
    checked(d_test_suite_require(((_held) ? true : false),                    \
                                 (_what),                                     \
                                 __FILE__,                                    \
                                 __LINE__))

/**
 * @brief Makes a symbol row, for building sheets in the sections below.
 *
 * @param[in] _name  its name.
 * @param[in] _def   its definition.
 * @return the row.
 */
DRow
symbol(
    const std::string& _name,
    DDefKind           _def
)
{
    DRow made;
    made.name = _name;
    made.def  = _def;

    return made;
}

/**
 * @brief Makes a group row.
 *
 * @param[in] _name    its name.
 * @param[in] _prefix  its prefix.
 * @return the row.
 */
DRow
group(
    const std::string& _name,
    const std::string& _prefix
)
{
    DRow made;
    made.kind   = DRowKind::group;
    made.name   = _name;
    made.prefix = _prefix;

    return made;
}

/**
 * @brief Reads a resolved row's value by macro name.
 *
 * @param[in] _resolution  the resolution.
 * @param[in] _full        the macro name.
 * @return the value, or a sentinel.
 *
 * a resolved row's value by macro name, or a sentinel.
 */
DU64
value_of(
    const DResolution& _resolution,
    const std::string& _full
)
{
    const auto found = _resolution.by_full.find(_full);

    // no row by that name: the sentinel
    if (found == _resolution.by_full.end())
    {
        return 0xDEADBEEFu;
    }

    return _resolution.find(found->second)->value;
}

/**
 * @brief Whether a resolution has an issue of a level whose message holds a
 *        phrase.
 *
 * @param[in] _resolution  the resolution.
 * @param[in] _level       the issue's severity.
 * @param[in] _phrase      text the message must hold.
 * @return `true` if one such issue was reported.
 */
bool
has_issue(
    const DResolution& _resolution,
    DSeverity          _level,
    const std::string& _phrase
)
{
    // each issue
    for (const DIssue& each : _resolution.issues)
    {
        // of the level, with the phrase in its message
        if ( (each.level == _level) &&
             (each.message.find(_phrase) != std::string::npos) )
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Whether a text holds a phrase.
 *
 * @param[in] _text    the text.
 * @param[in] _phrase  the phrase.
 * @return `true` if the phrase is found anywhere in the text.
 */
bool
contains(
    const std::string& _text,
    const std::string& _phrase
)
{
    return (_text.find(_phrase) != std::string::npos);
}

/**
 * @brief Whether a list of a sheet file's paths holds one.
 *
 * @param[in] _paths  the paths, as the file lists them.
 * @param[in] _path   the path to look for, whole.
 * @return `true` if one of the paths is it.
 */
bool
has_path(
    const std::vector<std::string>& _paths,
    const std::string&              _path
)
{
    // each path
    for (const std::string& each : _paths)
    {
        // the one asked for
        if (each == _path)
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Measures a text's longest line.
 *
 * @param[in] _text  the text.
 * @return its length.
 *
 * the length of a text's longest line.
 */
std::size_t
longest_line(
    const std::string& _text
)
{
    std::size_t start   = 0;
    std::size_t longest = 0;

    // each line
    while (start < _text.size())
    {
        std::size_t end = _text.find('\n',
                                     start);

        // the last line, with no newline after it
        if (end == std::string::npos)
        {
            end = _text.size();
        }

        longest = (end - start > longest) ? (end - start) : longest;
        start   = end + 1;
    }

    return longest;
}

/**
 * @brief Evaluates a text in a fresh environment, with some definitions first.
 *
 * @param[in] _text     the text.
 * @param[in] _level    the language level.
 * @param[in] _model    the data model.
 * @param[in] _defines  the definitions, as #define lines.
 * @return the result.
 *
 * a text evaluated in a fresh environment, with some definitions first.
 */
DCResult
c_eval(
    const std::string& _text,
    DStandard          _level = DStandard::c99,
    DDataModel         _model = DDataModel::llp64,
    const std::string& _defines = std::string()
)
{
    DCSettings settings;
    settings.level = _level;
    settings.model = _model;

    DCEnv                    env(settings);
    std::vector<std::string> notes;

    (void)run_directives(env,
                         _defines,
                         notes);

    return env.evaluate(_text,
                        DCScope{});
}

/**
 * @brief Whether an evaluation said something of a level, with a phrase in it.
 *
 * @param[in] _result  the evaluation's result.
 * @param[in] _level   the diagnostic's level.
 * @param[in] _phrase  text the diagnostic must hold.
 * @return `true` if one such diagnostic was given.
 */
bool
said(
    const DCResult&    _result,
    DCLevel            _level,
    const std::string& _phrase
)
{
    // each diagnostic
    for (const DCDiagnostic& each : _result.diagnostics)
    {
        // of the level, with the phrase in its text
        if ( (each.level == _level) &&
             (contains(each.text(),
                       _phrase)) )
        {
            return true;
        }
    }

    return false;
}


//==============================================================================
// 2.  THE SECTIONS
//==============================================================================

/**
 * @brief Tests the masks, runs of set bits, and the count and the ends of the
 *        bits set.
 *
 * The masks of a width and of a range; runs of set bits; and the count and the
 * ends of the bits set.
 *
 * Tests the following:
 * - width_mask at 0, 5 and 64
 * - range_mask, and a range past the top giving no bits
 * - a run found with its lowest bit and width, a run to the top too; bits with
 *   a gap are no run
 * - bit_count, lowest_set and highest_set
 */
void
bits_masks_and_runs()
{
    int lsb   = 0;
    int width = 0;

    D_BM_CHECK(width_mask(0) == 0,
               "width_mask(0)");
    D_BM_CHECK(width_mask(5) == 0x1Fu,
               "width_mask(5)");
    D_BM_CHECK(width_mask(64) == ~DU64(0),
               "width_mask(64)");
    D_BM_CHECK(range_mask(4,
                          3) == 0x70u,
               "range_mask(4, 3)");
    D_BM_CHECK(range_mask(64,
                          1) == 0,
               "range_mask past the top");
    D_BM_CHECK(( (is_run(0x70u,
                         lsb,
                         width))  &&
                 (lsb == 4)       &&
                 (width == 3) ),
               "0x70 is a run of 3 at 4");
    D_BM_CHECK(!is_run(0x50u,
                       lsb,
                       width),
               "0x50 is not a run");
    D_BM_CHECK(( (is_run(~DU64(0) << 60,
                         lsb,
                         width)) &&
                 (width == 4) ),
               "a run to the top");
    D_BM_CHECK(bit_count(0xF0F0u) == 8,
               "bit_count");
    D_BM_CHECK(( (lowest_set(0x80u) == 7) &&
                 (highest_set(0x80u) == 7) ),
               "lowest and highest set");

    return;
}

/**
 * @brief Tests rotations, reversals and sign extension.
 *
 * Rotations within a width, bits and bytes reversed, and a sign extended.
 *
 * Tests the following:
 * - a rotation wraps within the width, either way, and by more than the width
 * - bits reversed in 4; bytes reversed in 16, and in a width that is no whole
 *   bytes
 * - -1 and +7 sign-extended from 4 bits, and the most negative 64-bit number
 */
void
bits_movement()
{
    D_BM_CHECK(rotate_left(0x8u,
                           1,
                           4) == 0x1u,
               "rotate_left wraps in 4 bits");
    D_BM_CHECK(rotate_right(0x1u,
                            1,
                            4) == 0x8u,
               "rotate_right wraps in 4");
    D_BM_CHECK(rotate_left(0x1u,
                           9,
                           8) == 0x2u,
               "rotate by more than width");
    D_BM_CHECK(reverse_bits(0x1u,
                            4) == 0x8u,
               "reverse_bits in 4");
    D_BM_CHECK(reverse_bytes(0x1234u,
                             16) == 0x3412u,
               "reverse_bytes in 16");
    D_BM_CHECK(reverse_bytes(0x123u,
                             12) == 0x301u,
               "reverse_bytes of a part-byte width");
    D_BM_CHECK(sign_extend(0xFu,
                           4) == -1,
               "sign_extend -1");
    D_BM_CHECK(sign_extend(0x7u,
                           4) == 7,
               "sign_extend +7");
    D_BM_CHECK(sign_extend(DU64(1) << 63,
                           64) == (-9223372036854775807LL - 1),
               "sign_extend the most negative");

    return;
}

/*
bits_encodings
  Every encoding at every width to 8, at its default bias: each number in its
range encoded and decoded back, one past the top refused; then one pattern known
for each.
  Tests the following:
  - every number in range fits, and decode undoes encode
  - one past the top does not fit
  - -1 or -3 in 4 bits, as two's complement, ones' complement, sign-magnitude,
    and offset binary with a bias of 8
*/
void
bits_encodings()
{
    // each encoding
    for (int e = 0; e < ENCODING_COUNT; ++e)
    {
        const DEncoding which = static_cast<DEncoding>(e);

        // each width to 8, at its default bias
        for (int width = 1; width <= 8; ++width)
        {
            const DI64        bias  = default_bias(width);
            const DValueRange range = range_of(which,
                                               width,
                                               bias);

            // each number in the range
            for (DI64 v = range.low; v <= range.high; ++v)
            {
                DU64 bits = 0;

                D_BM_CHECK(encode(which,
                                  width,
                                  bias,
                                  v,
                                  bits),
                           "every number in range fits");
                D_BM_CHECK(decode(which,
                                  width,
                                  bias,
                                  bits) == v,
                           "decode undoes encode");
            }

            DU64 bits = 0;
            D_BM_CHECK(!encode(which,
                               width,
                               bias,
                               range.high + 1,
                               bits),
                       "one past the top does not fit");
        }
    }

    DU64 bits = 0;
    (void)encode(DEncoding::twos_complement,
                 4,
                 0,
                 -1,
                 bits);
    D_BM_CHECK(bits == 0xFu,
               "two's complement -1 in 4 bits");
    (void)encode(DEncoding::ones_complement,
                 4,
                 0,
                 -3,
                 bits);
    D_BM_CHECK(bits == 0xCu,
               "ones' complement -3 in 4 bits");
    (void)encode(DEncoding::sign_magnitude,
                 4,
                 0,
                 -3,
                 bits);
    D_BM_CHECK(bits == 0xBu,
               "sign-magnitude -3 in 4 bits");
    (void)encode(DEncoding::offset_binary,
                 4,
                 8,
                 -3,
                 bits);
    D_BM_CHECK(bits == 0x5u,
               "offset binary -3 in 4 bits, bias 8");

    return;
}

/**
 * @brief Tests reading and writing integers.
 *
 * Integers read in each radix and form a person writes them, what is refused,
 * and numbers written in binary and hex, grouped and signed.
 *
 * Tests the following:
 * - hex, binary, octal by a leading zero or by 0o; `'` and `_` separators;
 *   suffixes
 * - a negative number read as two's complement; 64 bits read, 65 an overflow
 * - refused: 8 in octal, no digits, a stray suffix
 * - format_bin and format_hex
 * - digits grouped: pairs in hex, threes in octal, eights in binary, the short
 *   group on the left; none when grouping is off
 * - format_signed
 */
void
bits_parsing()
{
    D_BM_CHECK(parse_integer("0x1F").value == 31,
               "hex");
    D_BM_CHECK(parse_integer("0b101").value == 5,
               "binary");
    D_BM_CHECK(parse_integer("017").value == 15,
               "a leading zero is octal");
    D_BM_CHECK(parse_integer("0o17").value == 15,
               "0o is octal");
    D_BM_CHECK(parse_integer(" 1'000 ").value == 1000,
               "' separators");
    D_BM_CHECK(parse_integer("1_000u").value == 1000,
               "_ and a suffix");
    D_BM_CHECK(parse_integer("0xFFull").value == 255,
               "ull");
    D_BM_CHECK(( (parse_integer("-1").negative) &&
                 (parse_integer("-1").value == ~DU64(0)) ),
               "negative is two's complement");
    D_BM_CHECK(parse_integer("0xFFFFFFFFFFFFFFFF").value == ~DU64(0),
               "64 bits");
    D_BM_CHECK(!parse_integer("0x10000000000000000").ok,
               "65 bits overflow");
    D_BM_CHECK(!parse_integer("08").ok,
               "8 is not octal");
    D_BM_CHECK(!parse_integer("").ok,
               "no digits");
    D_BM_CHECK(!parse_integer("12abc").ok,
               "a stray suffix");
    D_BM_CHECK(format_bin(0x5u,
                          8,
                          4,
                          '_') == "0000_0101",
               "format_bin");
    D_BM_CHECK(format_hex(0xABu,
                          4,
                          true) == "00AB",
               "format_hex");
    D_BM_CHECK(group_digits("",
                            2).empty(),
               "group empty");
    D_BM_CHECK(group_digits("A",
                            2) == "A",
               "group single digit");
    D_BM_CHECK(group_digits("ABC",
                            2) == "A BC",
               "hex uneven pair");
    D_BM_CHECK(group_digits("0000ABCD",
                            2) == "00 00 AB CD",
               "hex padded pairs");
    D_BM_CHECK(group_digits(format_oct(012345670u),
                            3) == "12 345 670",
               "octal three-digit groups");
    D_BM_CHECK(group_digits("1234567",
                            3) == "1 234 567",
               "octal uneven left group");
    D_BM_CHECK(format_bin(0x1234u,
                          16,
                          8,
                          ' ') == "00010010 00110100",
               "binary eight-digit groups");
    D_BM_CHECK(format_bin(0x1234u,
                          13,
                          8,
                          ' ') == "10010 00110100",
               "binary partial leading group");
    D_BM_CHECK(group_digits("12345678",
                            0) == "12345678",
               "group disabled");
    D_BM_CHECK(format_signed(-42) == "-42",
               "format_signed");

    return;
}

/**
 * @brief Tests wide values.
 *
 * Wide values at the seams between their words, and against the u64 functions
 * at every width they share: whatever moves or adds bits in 64 or fewer must do
 * the same to a wide value. Then what only a wide value can do: rotate and
 * shift past 64 bits, and read numbers of any width.
 *
 * Tests the following:
 * - the seams: bits, a field read and written across one, a whole word, a long
 *   run, trim and slice
 * - as the u64 functions do, at every width to 64
 * - past 64 bits: rotations and shifts past a word, a carry, -1 and a product,
 *   negative numbers, bytes reversed, runs across words
 * - text: hex past 64 bits, and runs as a person reads them
 * - numbers of any width read in hex, binary and decimal; a negative one past
 *   64 bits refused, and one past the widest sheet
 */
void
bits_wide()
{
    // the seams
    DWide v = DWide::bit(63) | DWide::bit(64) | DWide::bit(130);

    D_BM_CHECK(( (v.words() == 3)      &&
                 (v.count() == 3)      &&
                 (v.lowest() == 63)    &&
                 (v.highest() == 130)  &&
                 (v.next(64) == 64)    &&
                 (v.next(65) == 130)   &&
                 (v.next(131) == -1) ),
               "bits at the seams");
    D_BM_CHECK(DWide::run(60,
                          8).field(58,
                                   12) == 0x3FCu,
               "a field read across a seam");

    DWide w;
    w.put(60,
          10,
          0x3FFu);
    D_BM_CHECK(w == DWide::run(60,
                               10),
               "a field written across a seam");
    w.put(60,
          10,
          0);
    D_BM_CHECK(( (!w.any()) &&
                 (w.words() == 0) ),
               "and cleared, with no word left over");
    D_BM_CHECK(DWide::run(0,
                          64) == DWide(~DU64(0)),
               "a whole word");
    D_BM_CHECK(DWide::run(0,
                          200).count() == 200,
               "a long run");

    DWide t = DWide::run(0,
                         200);
    t.trim(130);
    D_BM_CHECK(( (t.count() == 130) &&
                 (t.highest() == 129) ),
               "trim");
    D_BM_CHECK(DWide::run(5,
                          1).slice(4,
                                   3) == DWide(0x2u),
               "slice");

    // against the u64 functions, at every width they share
    const DU64 samples[] = { 0x0u, 0x1u, 0x8000000000000000u,
                             0x0123456789ABCDEFu, 0xFFFFFFFFFFFFFFFFu,
                             0x00F0F0F0F0F0F0F0u };
    bool       same      = true;

    // each width to 64
    for (int width = 1; width <= 64; ++width)
    {
        // each sample, held to the width
        for (DU64 raw : samples)
        {
            const DU64  value = raw & width_mask(width);
            const DWide big(value);

            // rotations by none, by less than a word, by a word and by more
            for (int n : { 0, 1, 3, 8, 63, 64, 65 })
            {
                same = ( (same)                       &&
                         (rotate_left(big,
                                      n,
                                      width) ==
                          DWide(rotate_left(value,
                                            n,
                                            width)))  &&
                         (rotate_right(big,
                                       n,
                                       width) ==
                          DWide(rotate_right(value,
                                             n,
                                             width))) );
            }

            same = ( (same)                                          &&
                     (reverse_bits(big,
                                   width) ==
                      DWide(reverse_bits(value,
                                         width)))                    &&
                     (reverse_bytes(big,
                                    width) ==
                      DWide(reverse_bytes(value,
                                          width)))                   &&
                     (complement(big,
                                 width) ==
                      DWide(~value & width_mask(width)))             &&
                     (negate(big,
                             width) ==
                      DWide((~value + 1u) & width_mask(width)))      &&
                     (add(big,
                          DWide(0x1234u),
                          width) ==
                      DWide((value + 0x1234u) & width_mask(width)))  &&
                     (subtract(big,
                               DWide(7u),
                               width) ==
                      DWide((value - 7u) & width_mask(width)))       &&
                     (multiply(big,
                               10u,
                               width) ==
                      DWide((value * 10u) & width_mask(width)))      &&
                     (shift_left(big,
                                 3,
                                 width) ==
                      DWide((value << 3) & width_mask(width)))       &&
                     (shift_right(big,
                                  3) == DWide(value >> 3)) );
        }
    }

    D_BM_CHECK(same,
               "as the u64 functions do, at every width to 64");

    // and past 64
    D_BM_CHECK(rotate_left(DWide::bit(199),
                           1,
                           200) == DWide::bit(0),
               "a rotation round 200 bits");
    D_BM_CHECK(rotate_right(DWide::bit(0),
                            70,
                            200) == DWide::bit(130),
               "a rotation past a word");
    D_BM_CHECK(shift_left(DWide::bit(10),
                          120,
                          200) == DWide::bit(130),
               "a shift past two words");
    D_BM_CHECK(shift_left(DWide::bit(10),
                          190,
                          200) == DWide(),
               "and out of the width");
    D_BM_CHECK(shift_right(DWide::bit(130),
                           67) == DWide::bit(63),
               "a shift down across a seam");
    D_BM_CHECK(add(DWide(~DU64(0)),
                   DWide(1u),
                   200) == DWide::bit(64),
               "a carry into the next word");
    D_BM_CHECK(negate(DWide(1u),
                      128) == DWide::run(0,
                                         128),
               "-1 in 128 bits");
    D_BM_CHECK(multiply(DWide::bit(63),
                        4u,
                        200) == DWide::bit(65),
               "a product past a word");
    D_BM_CHECK(widen_signed(-2,
                            100) == (DWide::run(1,
                                                99)),
               "a negative number's 100 bits");
    D_BM_CHECK(reverse_bytes(DWide(0x1122u),
                             96) ==
                   (DWide::bit(80) | DWide::bit(84) | DWide::bit(89) |
                    DWide::bit(93)),
               "bytes reversed in 96 bits");

    int lsb   = 0;
    int width = 0;

    D_BM_CHECK(( (is_run(DWide::run(60,
                                    70),
                         lsb,
                         width))  &&
                 (lsb == 60)      &&
                 (width == 70) ),
               "a run across words");
    D_BM_CHECK(!is_run(DWide::bit(3) | DWide::bit(100),
                       lsb,
                       width),
               "not a run");

    // text
    D_BM_CHECK(format_hex(DWide::bit(68),
                          0,
                          true) == "100000000000000000",
               "hex past 64 bits");
    D_BM_CHECK(runs_text(DWide::run(4,
                                    4) | DWide::bit(12) | DWide::run(30,
                                                                     2),
                         8) ==
                   "bits 4..7, 12 and 30..31",
               "runs, as a person reads them");
    D_BM_CHECK(runs_text(DWide::bit(5),
                         8) == "bit 5",
               "one bit");
    D_BM_CHECK(runs_text(DWide(),
                         8) == "no bits",
               "no bits");
    D_BM_CHECK(runs_text(DWide(0x55u),
                         2) == "bits 0, 2 and 2 more runs",
               "runs past the most named");

    // reading numbers of any width
    D_BM_CHECK(parse_wide("0x1" + std::string(32,
                                              '0')).value == DWide::bit(128),
               "hex of 129 bits");
    D_BM_CHECK(parse_wide("0b1" + std::string(99,
                                              '0')).value == DWide::bit(99),
               "binary of 100 bits");
    D_BM_CHECK(parse_wide("340282366920938463463374607431768211456").value ==
                   DWide::bit(128),
               "decimal of 129 bits");
    D_BM_CHECK(parse_wide("0x7").value == DWide(7u),
               "a small one");
    D_BM_CHECK(( (parse_wide("-1").negative) &&
                 (parse_wide("-1").value == DWide(~DU64(0))) ),
               "a negative one, in 64 bits");
    D_BM_CHECK(!parse_wide("-0x1" + std::string(20,
                                                '0')).ok,
               "a negative one past 64 bits is refused");
    D_BM_CHECK(!parse_wide("0x1" + std::string(16384,
                                               '0')).ok,
               "past the widest sheet");
    D_BM_CHECK(!parse_wide("0x").ok,
               "no digits");

    return;
}

/**
 * @brief Looks up the expression sections' two names: A is 1, and B is 6.
 *
 * @param[in]  _name   the name.
 * @param[out] _value  the name's value, when it has one.
 * @param[out] _error  why it has none.
 * @return `true` for A or B; `false` for any other name, `_error` set.
 */
bool
lookup(
    const std::string& _name,
    DU64&              _value,
    std::string&       _error
)
{
    // A is 1
    if (_name == "A")
    {
        _value = 1;

        return true;
    }

    // B is 6
    if (_name == "B")
    {
        _value = 6;

        return true;
    }

    _error = "unknown name '" + _name + "'";

    return false;
}

/**
 * @brief Evaluates a text, with lookup's two names.
 *
 * @param[in] _text  the text.
 * @return the value; 0xBAD when it does not evaluate.
 *
 * The value parse_expression and evaluate give a text, with lookup's two names;
 * 0xBAD when it does not evaluate.
 */
DU64
eval(
    const std::string& _text
)
{
    const DEvaluation result = evaluate(parse_expression(_text),
                                        lookup);

    return result.ok ? result.value : 0xBADu;
}

/**
 * @brief Tests evaluating expressions.
 *
 * Expressions evaluated with two names, A = 1 and B = 6: precedence, the
 * operators and functions, and the errors.
 *
 * Tests the following:
 * - & tighter than |, and + tighter than <<
 * - complement, negation wrapping, division, modulo and logical not
 * - names and parentheses; BIT, MASK and GENMASK
 * - errors: an empty expression, an unclosed parenthesis, an unknown function
 *   or name, the wrong argument count, division by zero
 * - an overshift, reported
 */
void
expressions_evaluate()
{
    D_BM_CHECK(eval("1 | 2 & 3") == 3,
               "& binds tighter than |");
    D_BM_CHECK(eval("1 << 2 + 1") == 8,
               "+ binds tighter than <<");
    D_BM_CHECK(eval("~0 & 0xF") == 15,
               "complement");
    D_BM_CHECK(eval("-1") == ~DU64(0),
               "negation wraps");
    D_BM_CHECK(eval("(A | B) ^ 3") == 4,
               "names and parentheses");
    D_BM_CHECK(eval("BIT(3)") == 8,
               "BIT");
    D_BM_CHECK(eval("MASK(4)") == 15,
               "MASK");
    D_BM_CHECK(eval("GENMASK(7, 4)") == 0xF0u,
               "GENMASK");
    D_BM_CHECK(eval("10 / 3 * 3 + 10 % 3") == 10,
               "division and modulo");
    D_BM_CHECK(eval("!0 + !5") == 1,
               "logical not");

    D_BM_CHECK(!parse_expression("").ok(),
               "empty is an error");
    D_BM_CHECK(!parse_expression("(1 | 2").ok(),
               "unclosed parenthesis");
    D_BM_CHECK(!parse_expression("FOO(1)").ok(),
               "unknown function");
    D_BM_CHECK(!parse_expression("BIT(1, 2)").ok(),
               "wrong argument count");
    D_BM_CHECK(!evaluate(parse_expression("1 / 0"),
                         lookup).ok,
               "x / 0");
    D_BM_CHECK(!evaluate(parse_expression("C"),
                         lookup).ok,
               "unknown name");
    D_BM_CHECK(evaluate(parse_expression("1 << 64"),
                        lookup).overshift,
               "an overshift is reported");

    return;
}

/**
 * @brief Tests printing expressions as C.
 *
 * Expressions printed as C, by print_c.
 *
 * Tests the following:
 * - names renamed, counts plain, calls folded, a chain as one
 * - a left-grouped subtraction flattened
 * - a right-grouped one kept in its parentheses
 */
void
expressions_print()
{
    const DExpression parsed = parse_expression("A | B << 2 | GENMASK(3, 0)");
    const std::string text   =
        print_c(parsed,
                [](const std::string& _name) { return "D_" + _name; },
                [](DU64 _value) { return "0x" + format_hex(_value,
                                                           0,
                                                           true) + "u"; },
                lookup);

    D_BM_CHECK(text == "(D_A | (D_B << 2) | 0xFu)",
               "names renamed, counts plain, calls folded, one chain");

    const DExpression minus = parse_expression("A - B - 1");
    const std::string left  =
        print_c(minus,
                [](const std::string& _name) { return _name; },
                [](DU64 _value) { return format_dec(_value); },
                lookup);

    D_BM_CHECK(left == "(A - B - 1)",
               "a left-grouped subtraction flattens");

    const DExpression right = parse_expression("A - (B - 1)");
    const std::string kept  =
        print_c(right,
                [](const std::string& _name) { return _name; },
                [](DU64 _value) { return format_dec(_value); },
                lookup);

    D_BM_CHECK(kept == "(A - (B - 1))",
               "a right-grouped one does not");

    return;
}

/**
 * @brief Makes a sheet exercising names, kinds and checks.
 *
 * @return the sheet.
 */
DSheet
small()
{
    DSheet s = make_sheet("small",
                          16);
    s.prefix = "D_";

    const int flags = insert_row(s,
                                 0,
                                 -1,
                                 group("Flags",
                                       "F_"));

    DRow a = symbol("A",
                    DDefKind::bit);
    a.bit = 0;
    DRow b = symbol("B",
                    DDefKind::bit);
    b.bit = 0;   // overlaps A
    DRow mode = symbol("MODE",
                       DDefKind::range);
    mode.lsb   = 4;
    mode.width = 3;

    (void)insert_row(s,
                     flags,
                     -1,
                     a);
    (void)insert_row(s,
                     flags,
                     -1,
                     b);

    const int mode_id = insert_row(s,
                                   flags,
                                   -1,
                                   mode);

    DRow neg = symbol("NEG",
                      DDefKind::field_value);
    neg.field  = mode_id;
    neg.enc    = DEncoding::twos_complement;
    neg.number = -2;
    (void)insert_row(s,
                     flags,
                     -1,
                     neg);

    DRow wide = symbol("WIDE",
                       DDefKind::field_value);
    wide.field  = mode_id;
    wide.number = 9;   // does not fit 3 bits
    (void)insert_row(s,
                     flags,
                     -1,
                     wide);

    DRow lonely = group("Isolated",
                        "I_");
    lonely.isolate = true;

    const int isolated = insert_row(s,
                                    flags,
                                    -1,
                                    lonely);

    DRow inner = symbol("IN",
                        DDefKind::literal);
    inner.literal = 0x1234u;
    (void)insert_row(s,
                     isolated,
                     -1,
                     inner);

    DRow sum = symbol("SUM",
                      DDefKind::expression);
    sum.expr = "A | MODE";
    (void)insert_row(s,
                     0,
                     -1,
                     sum);

    DRow loop_a = symbol("LA",
                         DDefKind::expression);
    loop_a.expr = "LB + 1";
    DRow loop_b = symbol("LB",
                         DDefKind::expression);
    loop_b.expr = "LA + 1";
    (void)insert_row(s,
                     0,
                     -1,
                     loop_a);
    (void)insert_row(s,
                     0,
                     -1,
                     loop_b);

    DRow far = symbol("FAR",
                      DDefKind::bit);
    far.bit = 20;
    (void)insert_row(s,
                     0,
                     -1,
                     far);

    DRow bad = symbol("__BAD",
                      DDefKind::bit);
    bad.bit = 9;
    (void)insert_row(s,
                     0,
                     -1,
                     bad);

    return s;
}

/**
 * @brief Tests resolving names and values.
 *
 * small's sheet resolved: names by the prefix cascade, values and encodings,
 * and collisions; group names in the cascade; and the trim lists and their
 * inheritance, kept in a sheet file and in a bitfield.
 *
 * Tests the following:
 * - the cascade's names, a range's value, a negative number encoded and decoded
 * - an isolated group drops the groups around it; an expression's value
 * - two rows claiming bit 0, and the collision
 * - group names joining the cascade, in ancestor order, the tree's depth kept
 * - the trim lists applied to each component before joining
 * - naming settings, trims and inheritance kept through a sheet file and a
 *   bitfield
 * - inheritance turned off at an ancestor
 */
void
resolve_names_and_values()
{
    const DResolution r = resolve(small());

    D_BM_CHECK(value_of(r,
                        "D_F_A") == 0x1u,
               "the cascade names A D_F_A");
    D_BM_CHECK(value_of(r,
                        "D_F_MODE") == 0x70u,
               "MODE is bits 4..6");
    D_BM_CHECK(value_of(r,
                        "D_F_NEG") == (0x6u << 4),
               "-2 in three bits of two's complement is 110");
    D_BM_CHECK(r.find(r.by_full.at("D_F_NEG"))->number == -2,
               "NEG decodes to -2");
    D_BM_CHECK(value_of(r,
                        "D_I_IN") == 0x1234u,
               "an isolated group drops the groups around it");
    D_BM_CHECK(value_of(r,
                        "D_SUM") == 0x71u,
               "SUM is A | MODE");
    D_BM_CHECK(r.usage[0] == 2,
               "two allocations claim bit 0");
    D_BM_CHECK(r.collisions == 0x1u,
               "bit 0 collides");

    // group names can join the prefix cascade without changing sheets
    // that used groups only as organizational labels
    DSheet names = make_sheet("inheritance",
                              32);
    DRow   foo   = group("D_FOO_",
                         "");
    foo.name_children = true;
    const int foo_id = insert_row(names,
                                  0,
                                  -1,
                                  foo);
    DRow      bar    = group("BAR_",
                             "");
    bar.name_children = true;
    const int bar_id = insert_row(names,
                                  foo_id,
                                  -1,
                                  bar);
    (void)insert_row(names,
                     bar_id,
                     -1,
                     symbol("EXAMPLE",
                            DDefKind::bit));
    (void)insert_row(names,
                     foo_id,
                     -1,
                     symbol("BAZ",
                            DDefKind::bit));
    const DResolution cascade = resolve(names);
    D_BM_CHECK(cascade.by_full.count("D_FOO_BAR_EXAMPLE") == 1,
               "group names prefix grandchildren in ancestor order");
    D_BM_CHECK(cascade.by_full.count("D_FOO_BAZ") == 1,
               "group names prefix direct children");

    const DResolvedRow* const example =
        cascade.find(cascade.by_full.at("D_FOO_BAR_EXAMPLE"));

    D_BM_CHECK(example->depth == 2,
               "nested descendants retain their tree depth for indentation");

    // exact token lists: repeated boundary matches, both ends and
    // direction-specific trimming; affixes are never trimmed
    names.trim_both  = "__";
    names.trim_left  = "PRE_";
    names.trim_right = "_";
    find_row(names,
             foo_id)->name = "__D_FOO_";
    find_row(names,
             bar_id)->name = "PRE_BAR_";
    const int example_id = names.root.children[0].children[0].children[0].id;
    find_row(names,
             example_id)->name = "__EXAMPLE__";
    const DResolution trimmed = resolve(names);
    D_BM_CHECK(trimmed.by_full.count("D_FOOBAREXAMPLE") == 1,
               "the trim lists apply to each component before joining");

    DSheet      restored;
    std::string error;
    D_BM_CHECK(load_sheet(save_sheet(names),
                          restored,
                          error),
               "naming settings survive a saved sheet");
    D_BM_CHECK(( (restored.trim_both == names.trim_both)    &&
                 (restored.trim_left == names.trim_left)    &&
                 (restored.trim_right == names.trim_right)  &&
                 (find_row(restored,
                           foo_id)->name_children)          &&
                 (find_row(restored,
                           bar_id)->name_children) ),
               "trim lists and per-group inheritance survive roundtrip");
    D_BM_CHECK(resolve(restored).by_full.count("D_FOOBAREXAMPLE") == 1,
               "roundtrip preserves effective descendant names");

    const DJsonRead concise = read_json_sheet(write_bitfield(names));
    D_BM_CHECK(( (concise.ok) &&
                 (resolve(concise.result).by_full.count(
                      "D_FOOBAREXAMPLE") == 1) ),
               "bitfield export/import keeps inheritance and trimming");

    find_row(names,
             foo_id)->name_children = false;
    D_BM_CHECK(resolve(names).by_full.count("BAREXAMPLE") == 1,
               "disabling ancestor inheritance leaves nested group optional");

    return;
}

/**
 * @brief Tests nested ranges and symbolic definitions.
 *
 * A new document's root range, ranges nested in it with names inherited, and an
 * expression of their names: resolved, drawn, generated as a define, and kept
 * in both JSON forms; and allocations kept inside their ancestor ranges through
 * groups.
 *
 * Tests the following:
 * - a new document is a root range over every bit
 * - nested ranges and references resolve, ranges within ranges do not collide,
 *   and inherited names give the full prefix and the indent
 * - a preprocessor-style expression evaluates its symbols
 * - a range with rows collapses and expands; transparent overrides the palette
 * - the expression generated as a define, with its named dependencies
 * - the native and the concise JSON keep nested ranges, transparency, naming
 *   and expressions
 * - new allocations keep to their ancestor ranges through groups, and cannot
 *   escape them
 */
void
nested_ranges_and_symbolic_defines()
{
    DSheet s = make_document("nested",
                             16);
    D_BM_CHECK(s.root.children.size() == 1,
               "new document contains root");
    D_BM_CHECK(( (s.root.children.front().name == "root")          &&
                 (s.root.children.front().def == DDefKind::range)  &&
                 (s.root.children.front().lsb == 0)                &&
                 (s.root.children.front().width == 16) ),
               "root spans every bit");
    const int root_id = s.root.children.front().id;
    DRow*     root    = find_row(s,
                                 root_id);
    root->name          = "D_ERR_";
    root->name_children = true;
    root->transparent   = true;

    DRow array = symbol("ARRAY_",
                        DDefKind::range);
    array.lsb           = 4;
    array.width         = 8;
    array.name_children = true;
    const int array_id = insert_row(s,
                                    root_id,
                                    -1,
                                    array);
    DRow      index    = symbol("INDEX_",
                                DDefKind::range);
    index.lsb           = 5;
    index.width         = 2;
    index.name_children = true;
    const int index_id = insert_row(s,
                                    array_id,
                                    -1,
                                    index);

    DRow code = group("D_CODE_",
                      "");
    code.name_children = true;
    const int code_id    = insert_row(s,
                                      0,
                                      -1,
                                      code);
    DRow      code_array = symbol("ARRAY_",
                                  DDefKind::range);
    code_array.lsb           = 4;
    code_array.width         = 8;
    code_array.name_children = true;
    const int code_array_id = insert_row(s,
                                         code_id,
                                         -1,
                                         code_array);
    DRow      field         = symbol("FIELD",
                                     DDefKind::range);
    field.lsb   = 4;
    field.width = 8;
    (void)insert_row(s,
                     code_array_id,
                     -1,
                     field);
    DRow low = symbol("IDX_LO",
                      DDefKind::bit);
    low.bit = 5;
    (void)insert_row(s,
                     code_array_id,
                     -1,
                     low);
    DRow high = symbol("IDX_HI",
                       DDefKind::bit);
    high.bit = 6;
    (void)insert_row(s,
                     code_array_id,
                     -1,
                     high);

    DRow oob = symbol("OOB",
                      DDefKind::expression);
    oob.expr = "D_CODE_ARRAY_FIELD | (D_CODE_ARRAY_IDX_LO | \\\n"
               "                             D_CODE_ARRAY_IDX_HI)";
    const int         oob_id = insert_row(s,
                                          index_id,
                                          -1,
                                          oob);
    const DResolution r      = resolve(s);
    D_BM_CHECK(r.errors == 0,
               "nested ranges and references resolve");
    D_BM_CHECK(r.collisions == DWide(),
               "contained ranges do not collide");
    D_BM_CHECK(( (r.find(oob_id) != nullptr)                        &&
                 (r.find(oob_id)->full == "D_ERR_ARRAY_INDEX_OOB")  &&
                 (r.find(oob_id)->depth == 3) ),
               "three inherited range names produce full prefix and indent");
    D_BM_CHECK(value_of(r,
                        "D_ERR_ARRAY_INDEX_OOB") == 0xFF0u,
               "C preprocessor-style expression evaluates referenced symbols");
    D_BM_CHECK(( (open_groups(s,
                              index_id,
                              false) > 0)         &&
                 (find_row(s,
                           index_id)->collapsed)  &&
                 (open_groups(s,
                              index_id,
                              true) > 0)          &&
                 (!find_row(s,
                            index_id)->collapsed) ),
               "range nodes with children can collapse and expand");
    D_BM_CHECK(r.find(root_id)->colour == 0,
               "transparent overrides automatic palette");
    const DGenerated g = generate(s,
                                  r,
                                  "2026.10.14");
    D_BM_CHECK(contains(g.text,
                        "#define D_ERR_ARRAY_INDEX_OOB"),
               "the nested expression is emitted as a preprocessor define");
    D_BM_CHECK(contains(g.text,
                        "D_CODE_ARRAY_IDX_HI"),
               "its named dependencies are present in generated C");

    DSheet      reloaded;
    std::string error;
    D_BM_CHECK(load_sheet(save_sheet(s),
                          reloaded,
                          error),
               "native JSON roundtrips nested ranges");
    D_BM_CHECK(( (find_row(reloaded,
                           root_id)->transparent)     &&
                 (find_row(reloaded,
                           index_id)->name_children)  &&
                 (find_row(reloaded,
                           oob_id)->expr == oob.expr) ),
               "transparent, nested naming and expressions are persisted");
    const DJsonRead   concise     = read_json_sheet(write_bitfield(s));
    const DResolution concise_res = resolve(concise.result);
    D_BM_CHECK(( (concise.ok) &&
                 (concise_res.by_full.count("D_ERR_ARRAY_INDEX_OOB") == 1) ),
               "concise JSON roundtrips nested range names");
    DRow      intermediary    = group("HOLDER",
                                      "");
    const int intermediary_id = insert_row(s,
                                           index_id,
                                           -1,
                                           intermediary);
    D_BM_CHECK(next_free_bit(s,
                             intermediary_id) == 5,
               "new allocations respect range ancestors through groups");
    DRow outside = symbol("OUTSIDE",
                          DDefKind::bit);
    outside.bit = 15;
    (void)insert_row(s,
                     intermediary_id,
                     -1,
                     outside);
    D_BM_CHECK(has_issue(resolve(s),
                         DSeverity::error,
                         "allocation extends outside parent range"),
               "a child allocation cannot escape an ancestor range via groups");

    return;
}

/**
 * @brief Tests the issues a resolution reports.
 *
 * The issues a resolution reports.
 *
 * Tests the following:
 * - an overlap; a number too big for its field
 * - a cycle, as its chain, its rows left with no value
 * - a bit past the width, an error
 * - a reserved name
 * - a name defined twice, an error
 */
void
resolve_issues()
{
    const DResolution r = resolve(small());

    D_BM_CHECK(has_issue(r,
                         DSeverity::warning,
                         "shares bits 0x1 with B"),
               "the overlap is reported");
    D_BM_CHECK(has_issue(r,
                         DSeverity::warning,
                         "does not fit"),
               "a number too big for its field is reported");
    D_BM_CHECK(has_issue(r,
                         DSeverity::error,
                         "cycle: LA -> LB -> LA"),
               "the cycle is reported as its chain");
    D_BM_CHECK(has_issue(r,
                         DSeverity::error,
                         "outside the 16-bit width"),
               "a bit past the width is an error");
    D_BM_CHECK(has_issue(r,
                         DSeverity::warning,
                         "reserved"),
               "a reserved name is reported");
    D_BM_CHECK(r.find(r.by_full.at("D_LA"))->error.size() > 0,
               "a row in a cycle has no value");

    DSheet twice = small();
    DRow   again = symbol("SUM",
                          DDefKind::bit);
    (void)insert_row(twice,
                     0,
                     -1,
                     again);
    D_BM_CHECK(has_issue(resolve(twice),
                         DSeverity::error,
                         "defined twice"),
               "a name defined twice is an error");

    return;
}

/**
 * @brief Tests the tree's operations.
 *
 * Rows moved and removed in the tree, the next free bit, and an index that
 * finds what find_row does.
 *
 * Tests the following:
 * - a symbol moved into a group lands first; a group cannot hold itself
 * - a row removed is gone, and the next free bit passes over one still held
 * - an index finds each row, the root too, and nothing for a removed, a
 *   negative or an unknown id
 */
void
tree_operations()
{
    DSheet s = small();

    const int flags = s.root.children[0].id;
    const int sum   = s.root.children[1].id;
    const int first = s.root.children[0].children[0].id;

    D_BM_CHECK(move_row(s,
                        sum,
                        flags,
                        0),
               "a symbol moves into a group");
    D_BM_CHECK(s.root.children[0].children[0].id == sum,
               "and lands first");
    D_BM_CHECK(!move_row(s,
                         flags,
                         flags,
                         0),
               "a group cannot hold itself");
    D_BM_CHECK(remove_row(s,
                          first),
               "a row is removed");
    D_BM_CHECK(find_row(s,
                        first) == nullptr,
               "and is gone");
    D_BM_CHECK(next_free_bit(s,
                             flags) == 1,
               "B still holds bit 0, so bit 1 is the next free");

    // an index finds every row find_row does, and nothing else
    const DRowIndex index(s);
    bool            agrees = (index.find(s.root.id) == &s.root);

    walk(s,
         [&index, &s, &agrees](const DRow& _row, const DRow&, int)
         {
             agrees = ( (agrees)                                    &&
                        (index.find(_row.id) == find_row(s,
                                                         _row.id))  &&
                        (index.find(_row.id) == &_row) );

             return;
         });

    D_BM_CHECK(agrees,
               "an index finds each row, the root too");
    D_BM_CHECK(( (index.find(first) == nullptr)  &&
                 (index.find(-1) == nullptr)     &&
                 (index.find(s.next_id + 10) == nullptr) ),
               "and no row for a removed id, a negative one or one past them");

    return;
}

/**
 * @brief Tests groups opened and closed.
 *
 * Every group closed, from the root; one group opened with those within it, and
 * only those; a symbol and an unknown id changing nothing; and a second call
 * finding nothing left to change.
 *
 * Tests the following:
 * - every group closed from the root, none left open; nothing to close the
 *   second time
 * - a group opened alone, not the one around it; the outer one, its inner one
 *   already open
 * - a symbol, and an id no row has, change nothing
 * - all closed again, then all opened
 */
void
groups_opened_and_closed()
{
    DSheet s = small();

    const int flags    = s.root.children[0].id;
    const int isolated = s.root.children[0].children.back().id;
    const int sum      = s.root.children[1].id;

    // groups: how many groups are closed, and how many open
    auto groups = [&s](int& _closed, int& _open)
    {
        _closed = 0;
        _open   = 0;

        walk(s,
             [&_closed, &_open](const DRow& _row, const DRow&, int)
             {
                 // a group: closed or open
                 if (_row.kind == DRowKind::group)
                 {
                     _closed += _row.collapsed ? 1 : 0;
                     _open   += _row.collapsed ? 0 : 1;
                 }

                 return;
             });

        return;
    };

    int closed = 0;
    int open   = 0;

    D_BM_CHECK(find_row(s,
                        isolated)->kind == DRowKind::group,
               "the sheet has a group within a group");
    D_BM_CHECK(open_groups(s,
                           s.root.id,
                           false) == 2,
               "closing every group closes both");
    groups(closed,
           open);
    D_BM_CHECK(( (closed == 2)  &&
                 (open == 0)    &&
                 (!s.root.collapsed) ),
               "and leaves none open, the root as it was");
    D_BM_CHECK(open_groups(s,
                           s.root.id,
                           false) == 0,
               "a second time, nothing is left to close");

    D_BM_CHECK(open_groups(s,
                           isolated,
                           true) == 1,
               "a group opened alone");
    D_BM_CHECK(( (!find_row(s,
                            isolated)->collapsed) &&
                 (find_row(s,
                           flags)->collapsed) ),
               "and not the group around it");
    D_BM_CHECK(open_groups(s,
                           flags,
                           true) == 1,
               "the outer group, with its inner one already open");

    D_BM_CHECK(open_groups(s,
                           sum,
                           false) == 0,
               "a symbol has no groups");
    D_BM_CHECK(open_groups(s,
                           9999,
                           false) == 0,
               "nor has an id no row has");

    D_BM_CHECK(open_groups(s,
                           s.root.id,
                           false) == 2,
               "closing all again closes both");
    D_BM_CHECK(open_groups(s,
                           s.root.id,
                           true) == 2,
               "and opening all, both");
    groups(closed,
           open);
    D_BM_CHECK(( (closed == 0) &&
                 (open == 2) ),
               "and leaves every group open");

    return;
}

/**
 * @brief Tests the operations on a value.
 *
 * Each operation on a value, and the flow of bits it makes.
 *
 * Tests the following:
 * - a left shift drops the top bit; an arithmetic shift copies the sign
 * - a rotation wraps; negate; bytes swapped; a bit cleared
 * - a rotation's flow, bit 0 from bit 3; an add moves nothing, so has no flow
 */
void
operations_values()
{
    D_BM_CHECK(apply_op(DOpKind::shift_left,
                        0x81u,
                        1,
                        8) == 0x02u,
               "shift left drops the top bit");
    D_BM_CHECK(apply_op(DOpKind::shift_arith,
                        0x80u,
                        2,
                        8) == 0xE0u,
               "an arithmetic shift copies the sign");
    D_BM_CHECK(apply_op(DOpKind::rotate_left,
                        0x81u,
                        1,
                        8) == 0x03u,
               "rotate left wraps");
    D_BM_CHECK(apply_op(DOpKind::negate,
                        0x01u,
                        0,
                        8) == 0xFFu,
               "negate");
    D_BM_CHECK(apply_op(DOpKind::swap_bytes,
                        0x1234u,
                        0,
                        16) == 0x3412u,
               "swap bytes");
    D_BM_CHECK(apply_op(DOpKind::clear_bit,
                        0xFFu,
                        3,
                        8) == 0xF7u,
               "clear bit");

    const std::vector<int> flow = bit_flow(DOpKind::rotate_left,
                                           1,
                                           4);

    D_BM_CHECK(( (flow.size() == 4)  &&
                 (flow[0] == 3)      &&
                 (flow[1] == 0) ),
               "rotate left: bit 0 comes from bit 3");
    D_BM_CHECK(bit_flow(DOpKind::add,
                        1,
                        4).empty(),
               "add moves nothing, so has no flow");

    return;
}

/**
 * @brief Tests an operation previewed, then applied.
 *
 * An operation previewed over three rows, then applied: bits and ranges move as
 * they are, an expression follows its operands, and the collision it ends is
 * gone; an expression shifted alone is wrapped; a range a rotation splits
 * becomes a literal.
 *
 * Tests the following:
 * - the preview: three targets; a bit stays a bit, a range a range, an
 *   expression whose operands move moves with them
 * - applied: bit 1 claimed, the collision gone, three rows changed, each where
 *   the preview put it, the expression written as before
 * - an expression shifted alone, wrapped in the shift, with the value its
 *   preview showed
 * - a range split by a rotation, a literal
 */
void
operations_preview_and_apply()
{
    DSheet            s    = small();
    const DResolution r    = resolve(s);
    const int         a    = r.by_full.at("D_F_A");
    const int         mode = r.by_full.at("D_F_MODE");
    const int         sum  = r.by_full.at("D_SUM");

    const DOpPreview preview = preview_op(s,
                                          r,
                                          { a, mode, sum },
                                          DOpKind::shift_left,
                                          1,
                                          true);

    D_BM_CHECK(preview.rows.size() == 3,
               "three targets");
    D_BM_CHECK(preview.rows[0].rewrite == "bit 0 -> bit 1",
               "a bit stays a bit");
    D_BM_CHECK(preview.rows[1].rewrite == "bits 4..6 -> bits 5..7",
               "a range stays a range");
    D_BM_CHECK(preview.rows[2].rewrite == "follows its operands",
               "an expression whose operands move moves with them");
    D_BM_CHECK(preview.usage_after[1] == 1,
               "bit 1 is claimed after");
    D_BM_CHECK(preview.collisions_after == 0,
               "and the collision is gone");

    const int         changed = apply_op_to(s,
                                            r,
                                            { a, mode, sum },
                                            DOpKind::shift_left,
                                            1,
                                            false);
    const DResolution after   = resolve(s);

    D_BM_CHECK(changed == 3,
               "three rows changed");
    D_BM_CHECK(value_of(after,
                        "D_F_A") == 0x2u,
               "A is now bit 1");
    D_BM_CHECK(value_of(after,
                        "D_F_MODE") == 0xE0u,
               "MODE is now bits 5..7");
    D_BM_CHECK(value_of(after,
                        "D_SUM") == 0xE2u,
               "SUM follows its operands");
    D_BM_CHECK(find_row(s,
                        sum)->expr == "A | MODE",
               "and is written as before");

    // an expression shifted alone is wrapped in the shift
    DSheet            alone  = small();
    const DResolution aloner = resolve(alone);
    const int         lone   = aloner.by_full.at("D_SUM");
    (void)apply_op_to(alone,
                      aloner,
                      { lone },
                      DOpKind::shift_left,
                      1,
                      false);
    D_BM_CHECK(find_row(alone,
                        lone)->expr == "(A | MODE) << 1",
               "an expression alone is wrapped");
    D_BM_CHECK(value_of(resolve(alone),
                        "D_SUM") == 0xE2u,
               "and has the value its preview showed");

    // a range rotated across the top is no longer one run
    DSheet            wrap  = small();
    const DResolution wrapr = resolve(wrap);
    (void)apply_op_to(wrap,
                      wrapr,
                      { wrapr.by_full.at("D_F_MODE") },
                      DOpKind::rotate_left,
                      11,
                      false);
    D_BM_CHECK(find_row(wrap,
                        wrapr.by_full.at("D_F_MODE"))->def ==
                   DDefKind::literal,
               "a range split by a rotation becomes a literal");

    return;
}

/**
 * @brief Tests generating macros.
 *
 * uart_cr generated as macros, in the guide's layout.
 *
 * Tests the following:
 * - the example has no errors
 * - the guard, a bit, a padded hex literal, a range's getter template, an
 *   expression with macro names
 * - a hand-written macro, its body's names replaced
 * - the table of contents, a numbered section, a brief, the guard's end
 * - no line past 80 characters
 */
void
generator_macros()
{
    DSheet            s = make_example("uart_cr");
    const DResolution r = resolve(s);
    const DGenerated  g = generate(s,
                                   r,
                                   "2026.10.04");

    D_BM_CHECK(r.errors == 0,
               "the example has no errors");
    D_BM_CHECK(contains(g.text,
                        "#ifndef UART_CR_H\n#define UART_CR_H 1"),
               "the guard");
    D_BM_CHECK(contains(g.text,
                        "#define UART_CR_EN"),
               "a bit");
    D_BM_CHECK(contains(g.text,
                        "0x00000001u"),
               "a padded hex literal");
    D_BM_CHECK(contains(g.text,
                        "#define UART_CR_PARITY_GET(x)"),
               "a range's getter template");
    D_BM_CHECK(contains(g.text,
                        "(UART_CR_EN | UART_CR_TXEN | UART_CR_RXEN"),
               "an expression with macro names, as one list");
    D_BM_CHECK(contains(g.text,
                        "#define UART_CR_IS_ENABLED(x) "),
               "a hand-written macro");
    D_BM_CHECK(contains(g.text,
                        "(((x) & UART_CR_EN) != 0)"),
               "its body's names replaced");
    D_BM_CHECK(contains(g.text,
                        "TABLE OF CONTENTS"),
               "a table of contents");
    D_BM_CHECK(contains(g.text,
                        "// 1.  ENABLES"),
               "a numbered section");
    D_BM_CHECK(contains(g.text,
                        "//   constant: enables the UART."),
               "a brief");
    D_BM_CHECK(contains(g.text,
                        "#endif  // UART_CR_H"),
               "the guard's end");

    // the generator keeps to the guide's 80 characters where it can
    D_BM_CHECK(longest_line(g.text) <= 80,
               "no line past 80 characters");

    return;
}

/**
 * @brief Tests generating at each level and form.
 *
 * posix_mode generated at each level and form.
 *
 * Tests the following:
 * - C99: no binary literals, and a note says so
 * - C23: binary literals
 * - C++17: constants, in a namespace
 * - the shift radix, and the plain style with no table of contents
 */
void
generator_levels()
{
    DSheet s = make_example("posix_mode");
    s.gen.base  = DRadix::bin;
    s.gen.level = DStandard::c99;

    DGenerated g = generate(s,
                            resolve(s),
                            "2026.10.04");

    D_BM_CHECK(contains(g.text,
                        "0x"),
               "C99 has no binary literals");
    D_BM_CHECK(( (!g.notes.empty()) &&
                 (contains(g.notes[0],
                           "binary literals")) ),
               "and a note says so");

    s.gen.level = DStandard::c23;
    g           = generate(s,
                           resolve(s),
                           "2026.10.04");
    D_BM_CHECK(contains(g.text,
                        "0b"),
               "C23 has them");

    s.gen.lang       = DLanguage::cpp;
    s.gen.level      = DStandard::cpp17;
    s.gen.form       = DGenForm::constants;
    s.gen.name_space = "mode";
    g                = generate(s,
                                resolve(s),
                                "2026.10.04");
    D_BM_CHECK(contains(g.text,
                        "inline constexpr std::uint16_t MODE_OWNER_R"),
               "C++17 constants");
    D_BM_CHECK(contains(g.text,
                        "namespace mode"),
               "in a namespace");

    s.gen.base  = DRadix::shift;
    s.gen.form  = DGenForm::macros;
    s.gen.style = DGenStyle::plain;
    g           = generate(s,
                           resolve(s),
                           "2026.10.04");
    D_BM_CHECK(contains(g.text,
                        "(1u << 8)"),
               "the shift radix");
    D_BM_CHECK(!contains(g.text,
                         "TABLE OF CONTENTS"),
               "the plain style");

    return;
}

/**
 * @brief Tests files saved and loaded again.
 *
 * Every example saved, loaded and saved the same, its ids going on; and texts
 * that are no sheet refused.
 *
 * Tests the following:
 * - every example loads, saves the same, and its ids continue
 * - refused: a text that is not JSON, with where; JSON that is no sheet; a
 *   newer version
 */
void
files_round_trip()
{
    // each example
    for (const std::string& name : example_names())
    {
        const DSheet      original = make_example(name);
        const std::string first    = save_sheet(original);
        DSheet            loaded;
        std::string       error;

        D_BM_CHECK(load_sheet(first,
                              loaded,
                              error),
                   "an example loads");
        D_BM_CHECK(save_sheet(loaded) == first,
                   "and saves the same");
        D_BM_CHECK(loaded.next_id == original.next_id,
                   "ids continue");
    }

    DSheet      loaded;
    std::string error;

    D_BM_CHECK(!load_sheet("{ \"rows\": [",
                           loaded,
                           error),
               "not JSON");
    D_BM_CHECK(contains(error,
                        "line 1"),
               "with a position");
    D_BM_CHECK(!load_sheet("{ \"format\": \"x\" }",
                           loaded,
                           error),
               "not a sheet");
    D_BM_CHECK(!load_sheet("{ \"format\": \"bitwisedom.sheet\", "
                           "\"version\": 9 }",
                           loaded,
                           error),
               "a newer version");

    return;
}

/**
 * @brief Tests a history's steps.
 *
 * A history's steps, undone and redone to each end.
 *
 * Tests the following:
 * - a run of edits with one key, one step
 * - undo the run, then to the start; nothing left to undo
 * - redo, then to the end; nothing left to redo
 */
void
history_steps()
{
    DHistory steps;
    DSheet   s = make_sheet("h",
                            8);

    steps.record(s,
                 "");
    s.title = "one";
    steps.record(s,
                 "drag");
    s.title = "two";
    steps.record(s,
                 "drag");   // merges with the step before
    s.title = "three";

    D_BM_CHECK(steps.depth() == 2,
               "a run with one key is one step");
    D_BM_CHECK(( (steps.undo(s)) &&
                 (s.title == "one") ),
               "undo the run");
    D_BM_CHECK(( (steps.undo(s)) &&
                 (s.title == "h") ),
               "undo to the start");
    D_BM_CHECK(!steps.undo(s),
               "nothing left to undo");
    D_BM_CHECK(( (steps.redo(s)) &&
                 (s.title == "one") ),
               "redo");
    D_BM_CHECK(( (steps.redo(s)) &&
                 (s.title == "three") ),
               "redo to the end");
    D_BM_CHECK(!steps.can_redo(),
               "nothing left to redo");

    return;
}

/**
 * @brief Tests that every example resolves clean.
 *
 * Every example resolves clean.
 *
 * Tests the following:
 * - no example has an error, nor a warning
 */
void
examples_clean()
{
    // each example
    for (const std::string& name : example_names())
    {
        const DResolution r = resolve(make_example(name));

        D_BM_CHECK(r.errors == 0,
                   "no example has an error");
        D_BM_CHECK(r.warnings == 0,
                   "nor a warning");
    }

    return;
}

/**
 * @brief Tests the preprocessor's expansion.
 *
 * The preprocessor's expansion, and what it refuses.
 *
 * Tests the following:
 * - nine definitions read, and nothing said of them
 * - # spells its argument, its quotes escaped; ## pastes
 * - a macro is not replaced within its own replacement; a replacement is
 *   rescanned with what follows it
 * - __VA_OPT__ with and without variable arguments; `, ## __VA_ARGS__` drops
 *   the comma
 * - arguments expanded before substitution
 * - refused: the wrong number of arguments, a paste that makes no token, a
 *   macro defined in terms of itself, # before what is not a parameter
 */
void
cenv_expansion()
{
    DCSettings settings;
    settings.level = DStandard::c23;
    settings.model = DDataModel::lp64;

    DCEnv                    env(settings);
    std::vector<std::string> notes;
    const std::string        defines =
        "#define STR(x) #x\n"
        "#define CAT(a, b) a ## b\n"
        "#define SELF SELF + 1\n"
        "#define F(x) (x + 1)\n"
        "#define G F\n"
        "#define V(fmt, ...) fmt __VA_OPT__(+) __VA_ARGS__\n"
        "#define W(fmt, ...) fmt , ## __VA_ARGS__\n"
        "#define EMPTY\n"
        "#define TWO(a, b) ((a) * 10 + (b))\n";

    D_BM_CHECK(run_directives(env,
                              defines,
                              notes) == 9,
               "nine definitions");
    D_BM_CHECK(notes.empty(),
               "and nothing to say of them");
    D_BM_CHECK(env.expand("STR(a  +  \"b\")") == "\"a + \\\"b\\\"\"",
               "# spells its argument, its quotes escaped");
    D_BM_CHECK(env.expand("CAT(x, y)") == "xy",
               "## pastes");
    D_BM_CHECK(env.expand("SELF") == "SELF + 1",
               "a macro is not replaced within its own replacement");
    D_BM_CHECK(env.expand("G(2)") == "(2 + 1)",
               "a replacement is rescanned with what follows it");
    D_BM_CHECK(env.expand("V(1)") == "1",
               "__VA_OPT__ without variable arguments");
    D_BM_CHECK(env.expand("V(1, 2)") == "1 + 2",
               "and with them");
    D_BM_CHECK(env.expand("W(1)") == "1",
               ", ## __VA_ARGS__ drops the comma");
    D_BM_CHECK(env.expand("TWO(EMPTY 3, 4)") == "((3) * 10 + (4))",
               "arguments are expanded before substitution");

    DCResult result = env.evaluate("CAT(1, 2) + TWO(1, 2)",
                                   DCScope{});
    D_BM_CHECK(( (result.ok) &&
                 (result.value.bits == 24u) ),
               "12 + 12");

    result = env.evaluate("TWO(1)",
                          DCScope{});
    D_BM_CHECK(( (!result.ok) &&
                 (said(result,
                       DCLevel::error,
                       "takes 2 arguments (a, b), and is given 1")) ),
               "the wrong number of arguments");

    result = env.evaluate("CAT(+, -)",
                          DCScope{});
    D_BM_CHECK(( (!result.ok) &&
                 (said(result,
                       DCLevel::error,
                       "does not give one token")) ),
               "a paste that makes no token");

    result = env.evaluate("SELF",
                          DCScope{});
    D_BM_CHECK(( (!result.ok) &&
                 (said(result,
                       DCLevel::error,
                       "defined in terms of itself")) ),
               "a macro that names itself");

    DCMacro     bad;
    std::string error;
    bad.name          = "BAD";
    bad.function_like = true;
    bad.params        = { "x" };
    bad.body          = "#y";
    D_BM_CHECK(( (!env.define(bad,
                              error)) &&
                 (contains(error,
                           "not followed by a parameter")) ),
               "# before what is not a parameter");

    return;
}

/**
 * @brief Tests evaluating expressions as C and C++.
 *
 * Expressions evaluated as C and C++, at their levels and in their data models.
 *
 * Tests the following:
 * - an int, and an unsigned int
 * - a 1 shifted into the sign bit: undefined in C, not in C++17; a negative
 *   shifted left: undefined in C++17, not in C++20; a negative shift count
 * - long by the data model, 32 bits in LLP64 and 64 in LP64; sizeof by it too
 * - signed overflow, unsigned arithmetic wrapping, division by zero
 * - the arm of ?: not taken, and the right of a decided &&, not evaluated
 * - a narrowing conversion, noted; a negative meeting an unsigned type
 * - UINT64_C's suffix; C++'s casts, char and bool; a string
 * - a decimal literal's type, and a hexadecimal one's
 * - an unparenthesized body binding to its surroundings; an | that sets no bit
 */
void
cenv_evaluation()
{
    DCResult r = c_eval("0x0A00 | (1u << 3)");
    D_BM_CHECK(( (r.ok)                    &&
                 (r.value.bits == 0xA08u)  &&
                 (r.value.type.name == "unsigned int") ),
               "an int and an unsigned int");

    r = c_eval("1 << 31");
    D_BM_CHECK(( (r.undefined_behaviour) &&
                 (said(r,
                       DCLevel::warning,
                       "1 << 31 overflows int")) ),
               "C: a 1 shifted into the sign bit is undefined");

    r = c_eval("1 << 31",
               DStandard::cpp17);
    D_BM_CHECK(( (r.ok) &&
                 (r.value.as_signed() == -2147483647 - 1) ),
               "C++17: it is not");

    r = c_eval("-1 << 1",
               DStandard::cpp17);
    D_BM_CHECK(r.undefined_behaviour,
               "C++17: a negative shifted left is");

    r = c_eval("-1 << 1",
               DStandard::cpp20);
    D_BM_CHECK(( (r.ok) &&
                 (r.value.as_signed() == -2) ),
               "C++20: it is not");

    r = c_eval("(uint64_t)1 << -4");
    D_BM_CHECK(( (r.undefined_behaviour) &&
                 (said(r,
                       DCLevel::warning,
                       "shift count -4 is negative")) ),
               "a negative shift count");

    r = c_eval("1L << 40",
               DStandard::c99,
               DDataModel::llp64);
    D_BM_CHECK(r.undefined_behaviour,
               "LLP64's long is 32 bits");

    r = c_eval("1L << 40",
               DStandard::c99,
               DDataModel::lp64);
    D_BM_CHECK(( (r.ok) &&
                 (r.value.bits == (DU64(1) << 40)) ),
               "LP64's is 64");

    r = c_eval("INT_MAX + 1");
    D_BM_CHECK(( (r.undefined_behaviour) &&
                 (said(r,
                       DCLevel::warning,
                       "overflows int")) ),
               "signed overflow");

    r = c_eval("UINT32_MAX + 1u");
    D_BM_CHECK(( (r.ok) &&
                 (r.value.bits == 0u) ),
               "unsigned arithmetic wraps");

    r = c_eval("1 / 0");
    D_BM_CHECK(r.undefined_behaviour,
               "division by zero");

    r = c_eval("1 ? 2 : 1 / 0");
    D_BM_CHECK(( (r.ok)                &&
                 (r.value.bits == 2u)  &&
                 (r.diagnostics.empty()) ),
               "the arm of ?: not taken is not evaluated");

    r = c_eval("0 && (1 / 0)");
    D_BM_CHECK(( (r.ok) &&
                 (r.value.bits == 0u) ),
               "nor the right of a decided &&");

    r = c_eval("(int8_t)200");
    D_BM_CHECK(( (r.ok)                        &&
                 (r.value.as_signed() == -56)  &&
                 (said(r,
                       DCLevel::note,
                       "implementation-defined")) ),
               "a narrowing conversion, noted");

    r = c_eval("-1 < 0u");
    D_BM_CHECK(( (r.ok)                &&
                 (r.value.bits == 0u)  &&
                 (said(r,
                       DCLevel::note,
                       "becomes 4294967295")) ),
               "a negative meeting an unsigned type");

    r = c_eval("sizeof(uint64_t) + sizeof(long)",
               DStandard::c99,
               DDataModel::llp64);
    D_BM_CHECK(( (r.ok) &&
                 (r.value.bits == 12u) ),
               "sizeof, by the data model");

    r = c_eval("UINT64_C(1) << 63");
    D_BM_CHECK(( (r.ok)                             &&
                 (r.value.bits == (DU64(1) << 63))  &&
                 (r.value.type.name == "unsigned long long") ),
               "UINT64_C pastes its suffix on");

    r = c_eval("static_cast<std::uint8_t>(0x1FF) + std::uint16_t(1)",
               DStandard::cpp17);
    D_BM_CHECK(( (r.ok) &&
                 (r.value.bits == 256u) ),
               "C++'s casts");

    r = c_eval("'a' + true",
               DStandard::cpp17);
    D_BM_CHECK(( (r.ok) &&
                 (r.value.bits == 98u) ),
               "C++'s char and bool");

    r = c_eval("\"text\"");
    D_BM_CHECK(( (!r.ok) &&
                 (said(r,
                       DCLevel::error,
                       "a string is not an integer")) ),
               "a string");

    r = c_eval("4294967296",
               DStandard::c99,
               DDataModel::llp64);
    D_BM_CHECK(( (r.ok) &&
                 (r.value.type.name == "long long") ),
               "a decimal literal's type");

    r = c_eval("0xFFFFFFFF");
    D_BM_CHECK(( (r.ok) &&
                 (r.value.type.name == "unsigned int") ),
               "a hexadecimal literal's");

    r = c_eval("B_FLAG * 2",
               DStandard::c99,
               DDataModel::llp64,
               "#define A_FLAG 1\n#define B_FLAG A_FLAG << 2\n");
    D_BM_CHECK(( (r.ok) &&
                 (r.value.bits == 16u) ),
               "an unparenthesized body binds to its surroundings");

    r = c_eval("0xA00 | 0x800");
    D_BM_CHECK(( (r.ok) &&
                 (said(r,
                       DCLevel::note,
                       "'|' adds nothing")) ),
               "an | that sets no bit");

    return;
}

/**
 * @brief Tests directives, and names suggested for a misspelt one.
 *
 * Directives run, and names suggested for a misspelt one.
 *
 * Tests the following:
 * - GUARD, LANG and FEATURE defined, LANG as C
 * - a condition on a name nothing defines taken as true, and said to be
 * - a compiler's own name not assumed; #undef
 * - a suggestion for an abbreviation with a word too many, and for a letter
 *   left out; none for LO, which is not HI
 */
void
cenv_directives_and_names()
{
    DCEnv                    env(DCSettings{});
    std::vector<std::string> notes;
    const int                count = run_directives(env,
                                                    "#ifndef GUARD\n"
                                                    "#define GUARD 1\n"
                                                    "#if defined(__cplusplus)\n"
                                                    "#define LANG 2\n"
                                                    "#else\n"
                                                    "#define LANG 1\n"
                                                    "#endif\n"
                                                    "#if USER_FEATURE\n"
                                                    "#define FEATURE 1\n"
                                                    "#endif\n"
                                                    "#if _MSC_VER\n"
                                                    "#define MSVC 1\n"
                                                    "#endif\n"
                                                    "#ifdef GUARD\n"
                                                    "#undef GUARD\n"
                                                    "#endif\n"
                                                    "#endif\n",
                                                    notes);

    D_BM_CHECK(count == 3,
               "GUARD, LANG and FEATURE are defined");
    D_BM_CHECK(( (env.find("LANG") != nullptr) &&
                 (env.find("LANG")->body == "1") ),
               "as C, not C++");
    D_BM_CHECK(env.find("FEATURE") != nullptr,
               "a condition on a name nothing defines is taken as true");
    D_BM_CHECK(( (notes.size() == 1) &&
                 (contains(notes[0],
                           "USER_FEATURE")) ),
               "and said to be");
    D_BM_CHECK(env.find("MSVC") == nullptr,
               "a compiler's own name is not assumed");
    D_BM_CHECK(env.find("GUARD") == nullptr,
               "#undef");

    const std::vector<std::string> names = { "D_CODE_ARRAY_INDEX_VALID",
                                             "D_CODE_ARRAY_INDEX_HI",
                                             "D_CODE_ARRAY_INDEX_POS",
                                             "D_ERROR_ARRAY_INDEX_LO" };

    D_BM_CHECK(suggest("D_CODE_ARRAY_IDX_IS_VALID",
                       names) ==
                   std::vector<std::string>{ "D_CODE_ARRAY_INDEX_VALID" },
               "an abbreviation, and a word too many");
    D_BM_CHECK(suggest("D_CODE_ARRAY_IDX_IS_HI",
                       names) ==
                   std::vector<std::string>{ "D_CODE_ARRAY_INDEX_HI" },
               "the same, for HI");
    D_BM_CHECK(suggest("D_CODE_ARRAY_IDX_LO",
                       names).empty(),
               "LO is not HI");
    D_BM_CHECK(suggest("D_CODE_ARAY_INDEX_POS",
                       names) ==
                   std::vector<std::string>{ "D_CODE_ARRAY_INDEX_POS" },
               "a letter left out");

    return;
}

/**
 * @brief Tests macro rows resolved as C.
 *
 * Macro rows resolved as C, beside a group's symbol and the environment's
 * macros.
 *
 * Tests the following:
 * - a macro's value, a symbol's macro name in it, and its type
 * - undefined behaviour, where it happened
 * - a symbol's own name where its macro name belongs; a twin
 * - C's own braces, not placeholders; the environment's macros
 * - generated with nothing in error: a statement macro as written, a
 *   placeholder filled in
 */
void
resolve_macros_as_c()
{
    DSheet s = make_sheet("m",
                          32);
    s.gen.model   = DDataModel::llp64;
    s.environment = "#define HIDDEN 7\n";

    const int regs = insert_row(s,
                                0,
                                -1,
                                group("regs",
                                      "R_"));

    DRow flag = symbol("EN",
                       DDefKind::bit);
    flag.bit = 3;
    (void)insert_row(s,
                     regs,
                     -1,
                     flag);

    // add: a macro row at the top of the sheet
    auto add = [&s](const char* _name,
                    const char* _params,
                    const char* _body)
    {
        DRow made = symbol(_name,
                           DDefKind::macro);
        made.params = _params;
        made.body   = _body;
        (void)insert_row(s,
                         0,
                         -1,
                         made);
    };

    add("CODE",
        "",
        "({EN} | 0x100u)");
    add("SHIFTED",
        "n",
        "(1u << (n))");
    add("BAD",
        "",
        "SHIFTED(32)");
    add("LOCAL",
        "",
        "(EN | 1)");
    add("TWIN",
        "",
        "(0x108u)");
    add("BLOCK",
        "x",
        "do { (x) = 0; } while (0)");
    add("USES_ENV",
        "",
        "(HIDDEN + 1)");

    const DResolution r = resolve(s);

    D_BM_CHECK(value_of(r,
                        "CODE") == 0x108u,
               "a macro's value, a symbol's macro name in it");
    D_BM_CHECK(r.find(r.by_full.at("CODE"))->ctype == "unsigned int",
               "and its type");
    D_BM_CHECK(( (!r.find(r.by_full.at("BAD"))->has_value) &&
                 (has_issue(r,
                            DSeverity::warning,
                            "undefined behaviour: SHIFTED(32): shift count 32 "
                            "is not less than the 32-bit width of unsigned "
                            "int")) ),
               "undefined behaviour, where it happened");
    D_BM_CHECK(( (has_issue(r,
                            DSeverity::warning,
                            "EN is not defined")) &&
                 (has_issue(r,
                            DSeverity::warning,
                            "write {EN}")) ),
               "a symbol's own name where its macro name belongs");
    D_BM_CHECK(has_issue(r,
                         DSeverity::note,
                         "has the value of CODE"),
               "a twin");
    D_BM_CHECK(r.find(r.by_full.at("BLOCK"))->error.empty(),
               "C's own braces are not placeholders");
    D_BM_CHECK(value_of(r,
                        "USES_ENV") == 8u,
               "the environment's macros");
    D_BM_CHECK(r.errors == 0,
               "nothing in error");

    const DGenerated g = generate(s,
                                  r,
                                  "2026.10.09");

    D_BM_CHECK(( (contains(g.text,
                           "#define BLOCK(x)")) &&
                 (contains(g.text,
                           "do { (x) = 0; } while (0)")) ),
               "a statement macro, as written");
    D_BM_CHECK(contains(g.text,
                        "(R_EN | 0x100u)"),
               "a placeholder, filled in");

    return;
}

/**
 * @brief Tests importing the attachment of 2026.10.09.
 *
 * The code attached to the request of 2026.10.09, imported, generated, and read
 * back.
 *
 * Tests the following:
 * - 27 definitions: two literals and the rest macros, a group for each rule, 32
 *   bits wide
 * - the macros' values and types, shifts by a negative count, a call with one
 *   argument
 * - a misspelt name, and the name it meant; a name nothing is near
 * - generated with nothing in error: a macro as it is, a head on one line, a
 *   body's lines as they were laid out, a literal's digits, no line past 80
 *   characters
 * - the header read back, the same sheet
 */
void
import_the_attachment()
{
    DImportOptions options;
    options.title = "attachment";
    options.level = DStandard::c99;
    options.model = DDataModel::llp64;

    const DImported in = import_code(ATTACHMENT,
                                     options);

    D_BM_CHECK(( (in.ok) &&
                 (in.definitions == 27) ),
               "27 definitions");
    D_BM_CHECK(( (in.literals == 2) &&
                 (in.macros == 25) ),
               "two literals, and the rest macros");
    D_BM_CHECK(in.groups == 3,
               "a group for each rule");
    D_BM_CHECK(in.result.width == 32,
               "32 bits wide");

    const DResolution r = resolve(in.result);

    D_BM_CHECK(value_of(r,
                        "D_CODE_ARRAY_INDEX_HI") == 0xA08u,
               "D_CODE_ARRAY_INDEX_HI is 0xA08");
    D_BM_CHECK(r.find(r.by_full.at("D_CODE_ARRAY_INDEX_HI"))->ctype ==
                   "uint64_t",
               "a uint64_t");
    D_BM_CHECK(value_of(r,
                        "D_CODE_ARRAY_INDEX_POS") == 0xA00u,
               "D_CODE_ARRAY_INDEX_POS is 0xA00");
    D_BM_CHECK(has_issue(r,
                         DSeverity::note,
                         "has the value of D_CODE_BLOCK_ARRAY"),
               "as D_CODE_BLOCK_ARRAY is");
    D_BM_CHECK(has_issue(r,
                         DSeverity::warning,
                         "D_BYTE_BIT_R(3, 0): shift count -4 is negative"),
               "D_CODE_ARRAY_IS_BOUNDED shifts by -4");
    D_BM_CHECK(has_issue(r,
                         DSeverity::warning,
                         "D_BYTE_BIT_R(4, 0): shift count -5 is negative"),
               "D_CODE_ARRAY_INDEX_VALID by -5");
    D_BM_CHECK(has_issue(r,
                         DSeverity::warning,
                         "D_UINT_CAST takes 2 arguments (_bits, _value); this "
                         "body gives it 1"),
               "D_BIT_L calls D_UINT_CAST with one argument");
    D_BM_CHECK(has_issue(r,
                         DSeverity::warning,
                         "D_CODE_ARRAY_IDX_IS_VALID is not defined; did you "
                         "mean D_CODE_ARRAY_INDEX_VALID?"),
               "a misspelt name, and the name it meant");
    D_BM_CHECK(has_issue(r,
                         DSeverity::warning,
                         "D_CODE_ARRAY_FIELD is not defined"),
               "a name nothing is near");
    D_BM_CHECK(r.errors == 0,
               "nothing in error: a macro is written as it is");

    const DGenerated g = generate(in.result,
                                  r,
                                  "2026.10.09");

    D_BM_CHECK(contains(g.text,
                        "#define D_UINT_CAST(_bits, _value)"),
               "a head on one line");
    D_BM_CHECK(contains(g.text,
                        "\n      (_bits) <= 16 ? (uint16_t)(_value) :"),
               "a body's lines as they were laid out");
    D_BM_CHECK(contains(g.text,
                        "0x0A00\n"),
               "a literal's digits");
    D_BM_CHECK(longest_line(g.text) <= 80,
               "no line past 80 characters");

    // read back, it is the same
    const DImported   again = import_code(g.text,
                                          options);
    const DResolution back  = resolve(again.result);
    bool              same  = (again.definitions == 27);

    // each row the code defined
    for (const DResolvedRow& each : r.rows)
    {
        // not a symbol: passed over
        if (each.kind != DRowKind::symbol)
        {
            continue;
        }

        const auto found = back.by_full.find(each.full);

        // a macro name the header read back does not have
        if (found == back.by_full.end())
        {
            same = false;

            continue;
        }

        const DResolvedRow* other = back.find(found->second);
        const DRow*         first = find_row(in.result,
                                             each.id);
        const DRow*         then  = find_row(again.result,
                                             other->id);

        same = ( (same)                                &&
                 (other->has_value == each.has_value)  &&
                 (other->value == each.value)          &&
                 (first->def == then->def)             &&
                 (first->params == then->params)       &&
                 (first->body == then->body)           &&
                 (first->digits == then->digits) );
    }

    D_BM_CHECK(same,
               "the header read back is the same sheet");

    return;
}

/**
 * @brief Tests importing, and merging into a sheet.
 *
 * Code imported, then merged into a sheet; and a sheet's file told from code.
 *
 * Tests the following:
 * - two bits and a range read, a line of code left out, a brief read
 * - merged: three new, one replaced; a new one keeps its macro name, an old one
 *   takes the new definition; a range
 * - a sheet told from code, and code from a sheet
 */
void
import_and_merge()
{
    DImportOptions  options;
    const DImported in = import_code("// UART_CR_NEW\n"
                                     "//   constant: the new bit.\n"
                                     "#define UART_CR_NEW (1u << 30)\n"
                                     "#define UART_CR_EN (1u << 5)  // moved\n"
                                     "#define UART_CR_WIDE (0xFu << 12)\n"
                                     "#define UART_CR_TEXT \"text\"\n"
                                     "typedef int unused;\n",
                                     options);

    D_BM_CHECK(in.allocations == 3,
               "two bits and a range");
    D_BM_CHECK(in.skipped == 1,
               "a line of code left out");
    D_BM_CHECK(find_row(in.result,
                        1)->note == "the new bit",
               "a brief, read");

    DSheet            s = make_example("uart_cr");
    const DMerged     m = merge_rows(s,
                                     0,
                                     in.result);
    const DResolution r = resolve(s);

    D_BM_CHECK(( (m.added == 3) &&
                 (m.updated == 1) ),
               "three new, one replaced");
    D_BM_CHECK(value_of(r,
                        "UART_CR_NEW") == (DU64(1) << 30),
               "a new one keeps its macro name");
    D_BM_CHECK(value_of(r,
                        "UART_CR_EN") == (DU64(1) << 5),
               "an old one takes the new definition");
    D_BM_CHECK(value_of(r,
                        "UART_CR_WIDE") == (DU64(0xF) << 12),
               "a range");
    D_BM_CHECK(looks_like_sheet(save_sheet(s)),
               "a sheet is told from code");
    D_BM_CHECK(!looks_like_sheet(ATTACHMENT),
               "and code from a sheet");

    return;
}

/**
 * @brief Reads what a header's #define of a name says, the spaces before it
 *        trimmed.
 *
 * @param[in] _text  the header.
 * @param[in] _name  the name.
 * @return the text; empty when it has none on one line.
 *
 * what a header's #define of _name says, the spaces before it trimmed; empty
 * when it has none on one line.
 */
std::string
defined_as(
    const std::string& _text,
    const std::string& _name
)
{
    const std::string head = "\n#define " + _name + " ";
    const std::size_t at   = _text.find(head);

    // no #define of the name
    if (at == std::string::npos)
    {
        return std::string();
    }

    const std::size_t end   = _text.find('\n',
                                         at + 1);
    std::string       value = _text.substr(at + head.size(),
                                           end - at - head.size());
    const std::size_t first = value.find_first_not_of(' ');

    return (first == std::string::npos) ? std::string()
                                        : value.substr(first);
}

/**
 * @brief Tests generating a sheet wider than an integer.
 *
 * A sheet wider than an integer, written as arrays: the array macros, a place
 * for every bit and range, a value as its field holds it, a set of bits as an
 * initializer, a field across words read and written word by word, a range no
 * integer carries without its _GET and _SET, the templates of a wide sheet and
 * not a narrow one's, and the words' width.
 *
 * Tests the following:
 * - the wide sheet has no errors; its words' width, and how many words hold it
 * - a bit's test and place, a range's lowest bit, a value as its field holds it
 * - the wide templates, a field read across words, an expression as an array's
 *   initializer
 * - a range no integer carries has no _GET, and the notes say why
 * - no line past 80 characters
 * - C++'s constants, and bytes for words: a place an int, a set an array of
 *   words
 * - a narrow sheet has none of the wide templates; a sheet with no prefix names
 *   its arrays for its title
 */
void
generator_wide()
{
    DSheet s = make_sheet("wide",
                          200);
    s.prefix = "W_";

    DRow across = symbol("ACROSS",
                         DDefKind::range);
    across.lsb   = 28;
    across.width = 8;

    const int field = insert_row(s,
                                 0,
                                 -1,
                                 across);

    DRow minus = symbol("MINUS_ONE",
                        DDefKind::field_value);
    minus.field  = field;
    minus.number = -1;
    minus.enc    = DEncoding::twos_complement;
    insert_row(s,
               0,
               -1,
               minus);

    DRow huge = symbol("HUGE",
                       DDefKind::range);
    huge.lsb   = 100;
    huge.width = 80;
    insert_row(s,
               0,
               -1,
               huge);

    DRow top = symbol("TOP",
                      DDefKind::bit);
    top.bit = 199;
    insert_row(s,
               0,
               -1,
               top);

    DRow both = symbol("BOTH",
                       DDefKind::expression);
    both.expr = "W_TOP | W_MINUS_ONE";
    insert_row(s,
               0,
               -1,
               both);

    const DResolution r = resolve(s);
    const DGenerated  g = generate(s,
                                   r,
                                   "2026.10.11");

    D_BM_CHECK(r.errors == 0,
               "the wide sheet has no errors");
    D_BM_CHECK(defined_as(g.text,
                          "W_WORD_BITS") == "32",
               "its words' width");
    D_BM_CHECK(defined_as(g.text,
                          "W_WORDS") == "7",
               "how many words hold it");
    D_BM_CHECK(contains(g.text,
                        "#define W_TEST(a, n)"),
               "a bit's test");
    D_BM_CHECK(defined_as(g.text,
                          "W_TOP") == "199",
               "a bit is its place");
    D_BM_CHECK(defined_as(g.text,
                          "W_ACROSS") == "28",
               "and a range its lowest");
    D_BM_CHECK(defined_as(g.text,
                          "W_MINUS_ONE") == "0xFFu",
               "a value is the bits its field holds");
    D_BM_CHECK(contains(defined_as(g.text,
                                   "W_HUGE_SHIFT"),
                        "4"),
               "the wide templates: where in its word a range begins");
    D_BM_CHECK(( (contains(g.text,
                           "((unsigned long long)(a)[0]) >> 28)")) &&
                 (contains(g.text,
                           "((unsigned long long)(a)[1]) << 4)")) ),
               "a field across words is read from both");
    D_BM_CHECK(contains(g.text,
                        "#define W_BOTH"),
               "an expression");
    D_BM_CHECK(contains(g.text,
                        "{ 0xF0000000u, 0x0000000Fu,"),
               "is an array's initializer, lowest word first");
    D_BM_CHECK(!contains(g.text,
                         "#define W_HUGE_GET"),
               "a range no integer carries has no _GET");

    bool told = false;

    // each note, for the one that says why
    for (const std::string& each : g.notes)
    {
        told = ( (told) ||
                 (contains(each,
                           "W_HUGE_GET is left out")) );
    }

    D_BM_CHECK(told,
               "and the notes say why");
    D_BM_CHECK(longest_line(g.text) <= 80,
               "no line past 80 characters");

    // C++'s constants, and bytes for words
    s.gen.level = DStandard::cpp17;
    s.gen.lang  = DLanguage::cpp;
    s.gen.form  = DGenForm::constants;
    s.gen.word  = 8;

    const DGenerated cpp = generate(s,
                                    resolve(s),
                                    "2026.10.11");

    D_BM_CHECK(defined_as(cpp.text,
                          "W_WORDS") == "25",
               "25 bytes hold it");
    D_BM_CHECK(contains(cpp.text,
                        "inline constexpr int W_TOP = 199;"),
               "a place is an int");
    D_BM_CHECK(contains(cpp.text,
                        "inline constexpr std::uint8_t W_BOTH[W_WORDS] ="),
               "a set is an array of words");

    // a narrow sheet writes none of a wide one's templates
    DSheet           narrow = make_example("uart_cr");
    const DGenerated plain  = generate(narrow,
                                       resolve(narrow),
                                       "2026.10.11");

    D_BM_CHECK(!contains(plain.text,
                         "UART_CR_PARITY_WORD"),
               "a narrow sheet has none of the wide templates");
    D_BM_CHECK(bitset_prefix(make_sheet("x86 features",
                                        128)) ==
                   "X86_FEATURES_",
               "a sheet with no prefix names its arrays for its title");

    return;
}

// BITFIELD
//   constant: a bitfield as a person would write one, a key misspelt.
const char* const BITFIELD = R"json({
  "title": "dev", "width": 16, "prefix": "D_",
  "rows": [
    { "group": "Control", "prefix": "CTL_", "rows": [
      { "name": "EN", "bit": 0, "note": "on" },
      { "name": "MODE", "bits": "4..6",
        "values": { "SLOW": 1, "FAST": { "number": 2, "note": "fast" } } },
      { "name": "GAIN", "lsb": 8, "width": 4 },
      { "name": "GAIN_DOWN", "field": "D_CTL_GAIN", "number": -1,
        "encoding": "twos_complement" } ] },
    { "name": "ALL", "expr": "D_CTL_EN | D_CTL_MODE" },
    { "name": "MAGIC", "value": "0x0F00" },
    { "name": "MINUS", "value": -3 },
    { "name": "IS_ON", "params": "x", "body": "(((x) & {D_CTL_EN}) != 0)" },
    { "name": "TOP", "bit": 15, "nmae": "misspelt" } ],
  "generator": { "file_name": "dev.h" } })json";

/**
 * @brief Tests the JSON exchange.
 *
 * A bitfield as a person writes one, read as a sheet; what one may not say,
 * refused with where it was said; and every example through a bitfield and
 * through an export, and back, writing the same header and, from the export,
 * the same sheet file.
 *
 * Tests the following:
 * - a bitfield written by hand reads and resolves: values placed in their
 *   ranges by name, encodings, an expression, literals, the generator's
 *   settings
 * - a misspelt key passed over, and noted with where
 * - refused, with where: no width, two definitions, a value's range missing, a
 *   format it does not know
 * - a short row on one line, values that fit too; a row too long, a member to a
 *   line
 * - every example through a bitfield writes the same header; an export holds
 *   its sheet whole, and lists every row
 */
void
exchange_json()
{
    const DJsonRead read = read_json_sheet(BITFIELD);

    D_BM_CHECK(( (read.ok) &&
                 (read.shape == DJsonShape::bitfield) ),
               "a bitfield written by hand reads");

    const DResolution r = resolve(read.result);

    D_BM_CHECK(r.errors == 0,
               "and resolves without an error");
    D_BM_CHECK(value_of(r,
                        "D_CTL_FAST") == 0x20u,
               "a range's values are placed in it, by their own names");
    D_BM_CHECK(value_of(r,
                        "D_CTL_GAIN_DOWN") == 0xF00u,
               "a value names its range, and has its encoding");
    D_BM_CHECK(value_of(r,
                        "D_ALL") == 0x71u,
               "an expression");
    D_BM_CHECK(value_of(r,
                        "D_MAGIC") == 0xF00u,
               "a literal");
    D_BM_CHECK((r.find(r.by_full.at("D_MINUS"))->negative),
               "a negative one");
    D_BM_CHECK(read.result.gen.file_name == "dev.h",
               "the generator's settings it gives");
    D_BM_CHECK(( (read.notes.size() == 1)     &&
                 (contains(read.notes.front(),
                           "rows[5] (TOP)"))  &&
                 (contains(read.notes.front(),
                           "\"nmae\"")) ),
               "a misspelt key is passed over, and noted with where");

    // what a bitfield may not say, refused with where
    D_BM_CHECK(!read_json_sheet(R"json({ "rows": [] })json").ok,
               "it has a width");
    D_BM_CHECK(contains(read_json_sheet(
                            R"json({ "width": 8, "rows": [ { "group": "G",
                                 "rows": [ { "name": "BAD", "bit": 1,
                                             "expr": "X" } ] } ] })json").error,
                        "rows[0].rows[0] (BAD): two definitions"),
               "two definitions are refused, with the row's path");
    D_BM_CHECK(contains(read_json_sheet(
                            R"json({ "width": 8, "rows": [ { "name": "V",
                                 "field": "NOPE", "number": 1 } ]
                                 })json").error,
                        "names no row"),
               "a value's range must be there");
    D_BM_CHECK(!read_json_sheet(
                   R"json({ "format": "elsewhere.thing" })json").ok,
               "and a format it does not know is refused");

    // a row to a line, where it fits; one too long, a member to a line
    const std::string written = write_bitfield(read.result);

    D_BM_CHECK(contains(written,
                        "\n                { \"name\": \"EN\", \"bit\": 0, "
                        "\"note\": \"on\" },\n"),
               "a short row is written on one line");
    D_BM_CHECK(contains(written,
                        "\"values\": { \"SLOW\": 1, \"FAST\": "
                        "{ \"number\": 2, \"note\": \"fast\" } }\n"),
               "and values that fit, objects and all");

    DSheet long_note = make_sheet("long",
                                  8);
    DRow   noted     = symbol("A",
                              DDefKind::bit);
    noted.bit  = 0;
    noted.note = "a note long enough that its row will not fit on one line "
                 "of a hundred columns, however it is indented";
    (void)insert_row(long_note,
                     0,
                     -1,
                     noted);

    D_BM_CHECK(contains(write_bitfield(long_note),
                        "{\n            \"name\": \"A\",\n"),
               "a row too long for its line, a member to a line");

    // every example, there and back
    bool same_header = true;
    bool same_sheet  = true;
    bool every_row   = true;

    // each example, through a bitfield and an export
    for (const std::string& name : example_names())
    {
        const DSheet      original = make_example(name);
        const DResolution resolved = resolve(original);
        const DGenerated  header   = generate(original,
                                              resolved,
                                              "2026.10.11");
        const DJsonRead   through  = read_json_sheet(write_bitfield(original));
        const std::string all      = write_export(original,
                                                  resolved,
                                                  header);
        const DJsonRead   whole    = read_json_sheet(all);

        same_header = ( (same_header)  &&
                        (through.ok)   &&
                        (generate(through.result,
                                  resolve(through.result),
                                  "2026.10.11").text == header.text) );
        same_sheet  = ( (same_sheet)                             &&
                        (whole.ok)                               &&
                        (whole.shape == DJsonShape::everything)  &&
                        (save_sheet(whole.result) == save_sheet(original)) );

        // an export lists every row
        DJsonValue  parsed;
        std::string error;
        int         rows = 0;

        walk(original,
             [&rows](const DRow&, const DRow&, int)
             {
                 ++rows;
             });

        every_row = ( (every_row)                          &&
                      (parse_json(all,
                                  parsed,
                                  error))                  &&
                      (parsed.find("symbols") != nullptr)  &&
                      (static_cast<int>(
                           parsed.find("symbols")->items.size()) == rows) );
    }

    D_BM_CHECK(same_header,
               "a bitfield writes the same header as its sheet");
    D_BM_CHECK(same_sheet,
               "an export holds its sheet whole");
    D_BM_CHECK(every_row,
               "and lists every row");

    return;
}

/**
 * @brief Tests a macro's layout.
 *
 * A macro laid out as the guide lays one out, and evaluated.
 *
 * Tests the following:
 * - parameters one to a line, aligned after the parenthesis; a function-like
 *   macro of no parameters
 * - a body's own lines, the backslash at the 80th column
 * - a literal's least digits
 * - a body over lines, evaluated; a function-like macro has no value
 * - no line past 80 characters
 */
void
generator_macro_layout()
{
    DSheet s = make_sheet("layout",
                          32);
    s.gen.banner = false;
    s.gen.guard  = false;
    s.gen.pad    = false;

    DRow wide = symbol("D_A_MACRO_WITH_A_LONG_NAME_AND_PARAMETERS",
                       DDefKind::macro);
    wide.params = "_first_parameter, _second_parameter, _third";
    wide.body   = "((_first_parameter) + (_second_parameter) + (_third))";
    (void)insert_row(s,
                     0,
                     -1,
                     wide);

    DRow now = symbol("D_NOW",
                      DDefKind::macro);
    now.callable = true;
    now.body     = "(42)";
    (void)insert_row(s,
                     0,
                     -1,
                     now);

    DRow lines = symbol("D_LINES",
                        DDefKind::macro);
    lines.body = "( (1) |\n  (2) )";
    (void)insert_row(s,
                     0,
                     -1,
                     lines);

    DRow literal = symbol("D_LIT",
                          DDefKind::literal);
    literal.literal = 0xA00u;
    literal.fmt     = DRadix::hex;
    literal.suf     = DIntSuffix::none;
    literal.digits  = 4;
    (void)insert_row(s,
                     0,
                     -1,
                     literal);

    const DResolution r = resolve(s);
    const DGenerated  g = generate(s,
                                   r,
                                   "2026.10.09");

    D_BM_CHECK(contains(g.text,
                        "#define D_A_MACRO_WITH_A_LONG_NAME_AND_PARAMETERS("
                        "_first_parameter,"),
               "parameters spread, one to a line");
    D_BM_CHECK(contains(g.text,
                        "\n" + std::string(50,
                                           ' ') + "_second_parameter,"),
               "aligned after the parenthesis");
    D_BM_CHECK(contains(g.text,
                        "#define D_NOW()"),
               "a function-like macro of no parameters");
    const std::string first_line = "    ( (1) |";

    D_BM_CHECK(contains(g.text,
                        "\n" + first_line +
                            std::string(79 - first_line.size(),
                                        ' ') +
                            "\\\n      (2) )"),
               "a body's own lines, the backslash at the 80th column");
    D_BM_CHECK(contains(g.text,
                        "0x0A00\n"),
               "a literal's least digits");
    D_BM_CHECK(value_of(r,
                        "D_LINES") == 3u,
               "a body over lines, evaluated");
    D_BM_CHECK(!r.find(r.by_full.at("D_NOW"))->has_value,
               "a function-like macro has no value");
    D_BM_CHECK(longest_line(g.text) <= 80,
               "no line past 80 characters");

    return;
}

/**
 * @brief Tests the fields a sheet file holds beside its rows.
 *
 * The fields a sheet file holds beside its rows: the grid's columns and utility
 * rows, the environment, definition files, the data model, a literal's digits
 * and a callable macro; and what the simple exporter writes.
 *
 * Tests the following:
 * - utility rows and the value column hidden by default; the symbols and the
 *   bits shown; boxes off
 * - the environment, the imported header, column choices, the data model, a
 *   literal's digits and a callable macro kept through a file
 * - an imported #define supplying a symbolic value
 * - the simple exporter writes defines: a literal macro and a callable one
 */
void
files_new_fields()
{
    DSheet s = make_sheet("f",
                          32);
    s.environment = "#define X 1\n";
    s.definitions.push_back(DDefinitionSource{
        "external.h", "#define EXT_CONSTANT 42\n", false });
    D_BM_CHECK(( (!s.grid.show_probe) &&
                 (!s.grid.show_usage) ),
               "utility rows hidden by default");
    s.gen.model = DDataModel::ilp32;
    D_BM_CHECK(!s.grid.show_values,
               "value column hidden by default");
    D_BM_CHECK(( (s.grid.show_names) &&
                 (s.grid.show_bits) ),
               "symbols and bit visualizer visible by default");
    s.grid.show_values  = true;
    s.grid.show_bits    = false;
    s.grid.values_first = true;

    DRow literal = symbol("L",
                          DDefKind::literal);
    literal.digits = 6;
    (void)insert_row(s,
                     0,
                     -1,
                     literal);

    DRow macro = symbol("M",
                        DDefKind::macro);
    macro.callable = true;
    macro.body     = "(1)";
    (void)insert_row(s,
                     0,
                     -1,
                     macro);

    DRow external = symbol("FROM_HEADER",
                           DDefKind::macro);
    external.body = "EXT_CONSTANT";
    const int external_id = insert_row(s,
                                       0,
                                       -1,
                                       external);

    DSheet      loaded;
    std::string error;

    D_BM_CHECK(load_sheet(save_sheet(s),
                          loaded,
                          error),
               "it loads");
    D_BM_CHECK(loaded.environment == s.environment,
               "its environment");
    D_BM_CHECK(( (loaded.definitions.size() == 1)                   &&
                 (loaded.definitions.front().path == "external.h")  &&
                 (loaded.definitions.front().text ==
                  s.definitions.front().text) ),
               "the imported header survives a JSON round trip");
    D_BM_CHECK(( (loaded.grid.show_values)  &&
                 (!loaded.grid.show_bits)   &&
                 (loaded.grid.values_first) ),
               "column choices round trip");
    D_BM_CHECK(!loaded.grid.show_cell_boxes,
               "boxes remain off by default");
    D_BM_CHECK(loaded.gen.model == DDataModel::ilp32,
               "its data model");
    D_BM_CHECK(loaded.root.children[0].digits == 6,
               "a literal's digits");
    D_BM_CHECK(loaded.root.children[1].callable,
               "a callable macro");

    const DResolution   resolved    = resolve(s);
    const DResolvedRow* from_header = resolved.find(external_id);
    D_BM_CHECK(( (from_header != nullptr)  &&
                 (from_header->has_value)  &&
                 (from_header->value == 42u) ),
               "an imported #define can supply a symbolic value");
    const std::string defs = generate_simple_defines(s,
                                                     resolved);
    D_BM_CHECK(contains(defs,
                        "#define L "),
               "basic literal macro");
    D_BM_CHECK(contains(defs,
                        "#define M() (1)"),
               "callable macro");
    D_BM_CHECK(defs.find("#define ") != std::string::npos,
               "the simple exporter writes defines");

    return;
}

/**
 * @brief Tests File > New's sheet.
 *
 * File > New's sheet, the grid's square cells, and the rows' share of a cell's
 * width.
 *
 * Tests the following:
 * - a new document is one full-width range, root, with no fill
 * - holding one bit, FLAG, at bit 0: 0x...01, at any width
 * - which resolves clean, and is written to the header
 * - square cells are on in a new sheet, are turned off and kept so, and a file
 *   from before them opens with them on
 * - rows are four fifths of a cell's width in a new sheet; a share set is kept,
 *   and a file from before it opens at four fifths
 */
void
files_new_document()
{
    const DSheet made = make_document("untitled",
                                      32);

    D_BM_CHECK(( (made.root.children.size() == 1)                     &&
                 (made.root.children.front().name == "root")          &&
                 (made.root.children.front().def == DDefKind::range)  &&
                 (made.root.children.front().width == 32) ),
               "a new document is one full-width range");
    D_BM_CHECK(made.root.children.front().transparent,
               "with no fill");

    const DRow& root = made.root.children.front();

    D_BM_CHECK(( (root.children.size() == 1)                       &&
                 (root.children.front().kind == DRowKind::symbol)  &&
                 (root.children.front().def == DDefKind::bit)      &&
                 (root.children.front().bit == 0)                  &&
                 (root.children.front().name == "FLAG") ),
               "holding one bit, FLAG, at bit 0");

    const DResolution resolved = resolve(made);

    D_BM_CHECK(( (resolved.errors == 0) &&
                 (value_of(resolved,
                           "FLAG") == 0x1u) ),
               "whose value is 0x...01");
    D_BM_CHECK(resolved.find(root.id)->colour == 0,
               "the root drawn unfilled");
    D_BM_CHECK(resolved.find(root.children.front().id)->colour != 0,
               "its bit in a colour of the palette");
    D_BM_CHECK(contains(generate(made,
                                 resolved,
                                 "2026.10.18").text,
                        "#define FLAG"),
               "and FLAG is written to the header");
    D_BM_CHECK(value_of(resolve(make_document("narrow",
                                              8)),
                        "FLAG") == 0x1u,
               "at any width");

    // square cells: on, off and kept, and on for a file without them
    DSheet      squares = make_document("squares",
                                        32);
    DSheet      loaded;
    std::string error;

    D_BM_CHECK(squares.grid.square_cells,
               "cells are square in a new sheet");

    squares.grid.square_cells = false;
    D_BM_CHECK(( (load_sheet(save_sheet(squares),
                             loaded,
                             error)) &&
                 (!loaded.grid.square_cells) ),
               "turned off, they stay off in the file");

    std::string       older = save_sheet(make_document("older",
                                                       32));
    const std::string key   = "\"square_cells\"";
    const std::size_t at    = older.find(key);

    D_BM_CHECK(at != std::string::npos,
               "the file names them");

    // the key renamed, as in a file from before square cells
    if (at != std::string::npos)
    {
        older.replace(at,
                      key.size(),
                      "\"retired_key\"");
    }

    D_BM_CHECK(( (load_sheet(older,
                             loaded,
                             error)) &&
                 (loaded.grid.square_cells) ),
               "and a file from before them opens with them on");

    // the rows' share of the cells' width: four fifths, kept, and four
    // fifths for a file without it
    DSheet shorter = make_document("shorter",
                                   32);

    D_BM_CHECK(std::fabs(shorter.grid.cell_ratio - 0.8f) < 0.001f,
               "rows are four fifths of a cell's width in a new sheet");

    shorter.grid.cell_ratio = 1.0f;
    D_BM_CHECK(( (load_sheet(save_sheet(shorter),
                             loaded,
                             error)) &&
                 (std::fabs(loaded.grid.cell_ratio - 1.0f) < 0.001f) ),
               "a share set stays in the file");
    D_BM_CHECK(( (load_sheet(older,
                             loaded,
                             error)) &&
                 (std::fabs(loaded.grid.cell_ratio - 0.8f) < 0.001f) ),
               "and a file from before it opens at four fifths");

    return;
}

/**
 * @brief Tests what the symbols column lists each row by.
 *
 * What the symbols column lists each row by, kept with the sheet
 *
 * Tests the following:
 * - a new sheet lists its rows by their own names: not by value, and not by
 *   macro name; its values, when it does, as the header writes them
 * - by value, the choice is kept in the file, with the way the values are
 *   written, and the macro names
 * - every way of writing values is kept as itself
 * - a file from before the choice opens listing rows by name, as it did, and
 *   one with a way no one knows writes values as the header does
 */
void
files_names_by()
{
    DSheet      made = make_document("names",
                                     32);
    DSheet      loaded;
    std::string error;

    D_BM_CHECK(( (!made.grid.names_by_value)  &&
                 (!made.grid.full_names)      &&
                 (made.grid.names_value_form == DValueForm::written) ),
               "a new sheet lists its rows by their own names");

    made.grid.names_by_value   = true;
    made.grid.full_names       = true;
    made.grid.names_value_form = DValueForm::shift;

    D_BM_CHECK(( (load_sheet(save_sheet(made),
                             loaded,
                             error))           &&
                 (loaded.grid.names_by_value)  &&
                 (loaded.grid.full_names)      &&
                 (loaded.grid.names_value_form == DValueForm::shift) ),
               "by value, the choice is kept, the way and the macro names with "
               "it");

    bool kept = true;

    // each way of writing values, kept through a file
    for (int form = 0; form < VALUE_FORM_COUNT; ++form)
    {
        made.grid.names_value_form = static_cast<DValueForm>(form);

        kept = ( (kept)               &&
                 (load_sheet(save_sheet(made),
                             loaded,
                             error))  &&
                 (loaded.grid.names_value_form ==
                  static_cast<DValueForm>(form)) );
    }

    D_BM_CHECK(kept,
               "every way of writing values is kept as itself");

    std::string       older = save_sheet(made);
    const std::string key   = "\"names_by_value\"";
    const std::size_t at    = older.find(key);

    D_BM_CHECK(at != std::string::npos,
               "the file names the choice");

    // the key renamed, as in a file from before the choice
    if (at != std::string::npos)
    {
        older.replace(at,
                      key.size(),
                      "\"retired_key\"");
    }

    D_BM_CHECK(( (load_sheet(older,
                             loaded,
                             error))            &&
                 (!loaded.grid.names_by_value)  &&
                 (loaded.grid.full_names) ),
               "and a file from before it lists rows by name, as it did");

    // the last way kept, bits, made one no one knows
    std::string       odd  = save_sheet(made);
    const std::size_t from = odd.find("\"names_value_form\"");
    const std::size_t word = (from == std::string::npos)
                                 ? std::string::npos
                                 : odd.find("\"bits\"",
                                            from);

    // bits, the last way, made a word no one knows
    if (word != std::string::npos)
    {
        odd.replace(word,
                    6,
                    "\"runes\"");
    }

    D_BM_CHECK(( (word != std::string::npos)  &&
                 (load_sheet(odd,
                             loaded,
                             error))          &&
                 (loaded.grid.names_value_form == DValueForm::written) ),
               "and one with a way no one knows writes values as the header "
               "does");

    return;
}

/**
 * @brief Tests renaming, and the references followed.
 *
 * A row renamed: its macro name following, the references to it rewritten
 * wherever C names it and nowhere else, the sheet meaning what it meant; names
 * refused; and a group as code to paste.
 *
 * Tests the following:
 * - the rename made, the macro name following the name
 * - three references rewritten: in an expression by its own name, in a
 *   placeholder, by its macro name; not in a parameter or a string
 * - the sheet means what it meant, with nothing in error
 * - refused: another symbol's name, and what is no C name
 * - a group renamed
 * - a group as code to paste: its symbols, under its name, and nothing else
 */
void
rename_and_references()
{
    DSheet s = make_example("uart_cr");

    DRow check = symbol("CHECK",
                        DDefKind::macro);
    check.params = "EN";
    check.body   = "((EN) | UART_CR_EN | sizeof(\"UART_CR_EN\"))";
    (void)insert_row(s,
                     0,
                     -1,
                     check);

    const DResolution before   = resolve(s);
    const int         en       = before.by_full.at("UART_CR_EN");
    const int         preset   = before.by_full.at("UART_CR_DEFAULT");
    const int         enabled  = before.by_full.at("UART_CR_IS_ENABLED");
    const int         checking = before.by_full.at("UART_CR_CHECK");
    const DU64        value    = value_of(before,
                                          "UART_CR_DEFAULT");
    const DRenamed    done     = rename_row(s,
                                            en,
                                            "ENABLE");
    const DResolution after    = resolve(s);

    D_BM_CHECK(done.ok,
               "the rename is made");
    D_BM_CHECK(( (after.by_full.count("UART_CR_ENABLE") == 1) &&
                 (after.by_full.count("UART_CR_EN") == 0) ),
               "the macro name follows the name");
    D_BM_CHECK(done.references == 3,
               "three references rewritten");
    D_BM_CHECK(contains(find_row(s,
                                 preset)->expr,
                        "ENABLE |"),
               "in an expression, by its own name");
    D_BM_CHECK(find_row(s,
                        enabled)->body == "(((x) & {ENABLE}) != 0)",
               "in a placeholder");
    D_BM_CHECK(find_row(s,
                        checking)->body ==
                   "((EN) | UART_CR_ENABLE | sizeof(\"UART_CR_EN\"))",
               "by its macro name, but not a parameter or a string");
    D_BM_CHECK(value_of(after,
                        "UART_CR_DEFAULT") == value,
               "and the sheet means what it meant");
    D_BM_CHECK(after.errors == 0,
               "nothing in error");
    D_BM_CHECK(!rename_row(s,
                           en,
                           "TXEN").ok,
               "not to another symbol's name");
    D_BM_CHECK(!rename_row(s,
                           en,
                           "A-B").ok,
               "nor to what is no C name");
    D_BM_CHECK(rename_row(s,
                          find_row(s,
                                   1)->id,
                          "Switches").ok,
               "a group");

    // the group as code to paste: its symbols, under its name, alone
    const DResolution again = resolve(s);
    const DGenerated  code  = generate_code(s,
                                            again,
                                            { 1 });

    D_BM_CHECK(( (contains(code.text,
                           "// Switches")) &&
                 (contains(code.text,
                           "#define UART_CR_ENABLE")) ),
               "a group as code");
    D_BM_CHECK(( (!contains(code.text,
                            "UART_CR_PARITY"))  &&
                 (!contains(code.text,
                            "#ifndef"))         &&
                 (!contains(code.text,
                            "TABLE OF CONTENTS")) ),
               "and nothing else");

    return;
}

/**
 * @brief Tests colours and schemes.
 *
 * A new sheet's colours are all automatic, and the theme and scheme it is shown
 * with fill them in; what a sheet sets, it keeps in every theme, and a file
 * writes only that. A file from before themes were the window's had every
 * colour written out: its defaults are automatic again when read, and a colour
 * that was chosen stays chosen.
 *
 * Tests the following:
 * - a new sheet's colours automatic; a look the theme's and the scheme's, with
 *   nothing left automatic
 * - the automatic row colours from the scheme's palette
 * - a sheet's own colour kept in every theme and scheme
 * - the file writes only what the sheet set, no theme and no automatic colour;
 *   a sheet's colours given back to the scheme
 * - an old file: its defaults automatic again, its own colours kept
 */
void
colours_and_schemes()
{
    DSheet s = make_example("uart_cr");

    D_BM_CHECK(( (s.colours.palette == -1)  &&
                 (s.colours.accent == 0)    &&
                 (s.grid.minor.colour == 0) ),
               "a new sheet's colours are automatic");

    const DLook dark  = make_look(s,
                                  0,
                                  0);
    const DLook light = make_look(s,
                                  1,
                                  0);
    const DLook earth = make_look(s,
                                  1,
                                  2);

    D_BM_CHECK(( (dark.colours.theme == 0)                              &&
                 (light.colours.theme == 1)                             &&
                 (dark.colours.empty_cell != light.colours.empty_cell)  &&
                 (dark.grid.minor.colour != light.grid.minor.colour) ),
               "a look is the theme's");
    D_BM_CHECK(( (earth.colours.palette == 2)                            &&
                 (earth.colours.accent == scheme_for(1,
                                                     2).colours.accent)  &&
                 (earth.colours.accent != light.colours.accent) ),
               "and the scheme's");
    D_BM_CHECK(( (dark.colours.accent != 0)     &&
                 (dark.colours.selection != 0)  &&
                 (dark.grid.segments.colour != 0) ),
               "with nothing left automatic");

    // the automatic row colours follow the scheme's palette
    const DResolution vivid = resolve(s,
                                      make_look(s,
                                                0,
                                                0).colours);
    const DResolution blind = resolve(s,
                                      make_look(s,
                                                0,
                                                4).colours);
    const int         en    = vivid.by_full.at("UART_CR_EN");

    D_BM_CHECK(vivid.find(en)->colour != blind.find(en)->colour,
               "rows take their colours from the scheme's palette");

    // what the sheet sets, it keeps
    s.colours.accent  = 0x123456FFu;
    s.colours.palette = 3;

    D_BM_CHECK(( (make_look(s,
                            1,
                            2).colours.accent == 0x123456FFu) &&
                 (make_look(s,
                            0,
                            0).colours.palette == 3) ),
               "a sheet's own colour stays in every theme and scheme");

    // and a file writes only that
    const std::string text = save_sheet(s);
    DSheet            back;
    std::string       error;

    D_BM_CHECK(load_sheet(text,
                          back,
                          error),
               "the sheet reads back");
    D_BM_CHECK(( (back.colours.accent == 0x123456FFu)  &&
                 (back.colours.palette == 3)           &&
                 (back.colours.empty_cell == 0)        &&
                 (back.grid.minor.colour == 0) ),
               "with what it set, and the rest automatic");
    D_BM_CHECK(( (!contains(text,
                            "\"theme\"")) &&
                 (!contains(text,
                            "\"empty_cell\"")) ),
               "and the file names no theme and no automatic colour");

    automatic_colours(back);
    D_BM_CHECK(( (back.colours.accent == 0) &&
                 (back.colours.palette == -1) ),
               "a sheet's colours given back to the scheme");

    // a file from before: its defaults automatic, its choices kept
    const char* const old =
        "{\"format\":\"bitwisedom.sheet\",\"version\":1,\"title\":\"old\","
        "\"width\":8,\"colours\":{\"theme\":3,\"palette\":0,"
        "\"saturation\":0.7,\"value\":0.82,\"accent\":\"#2F6FE0FF\","
        "\"empty_cell\":\"#EEF0F4FF\",\"collision\":\"#AA0000FF\","
        "\"probe\":\"#FFC247FF\"},"
        "\"grid\":{\"minor\":{\"colour\":\"#C9CED8FF\"},"
        "\"major\":{\"colour\":\"#00FF00FF\"}},"
        "\"rows\":[{\"id\":1,\"kind\":\"symbol\",\"name\":\"A\","
        "\"def\":\"bit\",\"bit\":3}]}";
    DSheet            older;

    D_BM_CHECK(load_sheet(old,
                          older,
                          error),
               "an old file reads");
    D_BM_CHECK(( (older.colours.accent == 0)        &&
                 (older.colours.empty_cell == 0)    &&
                 (older.colours.probe == 0)         &&
                 (older.colours.palette == -1)      &&
                 (older.colours.saturation < 0.0f)  &&
                 (older.grid.minor.colour == 0) ),
               "its defaults are automatic");
    D_BM_CHECK(( (older.colours.collision == 0xAA0000FFu) &&
                 (older.grid.major.colour == 0x00FF00FFu) ),
               "and its own colours are kept");

    return;
}

/**
 * @brief Lists the local names of a group's rows, in an order of the
 *        resolution's.
 *
 * @param[in] _res    the resolution.
 * @param[in] _order  the order.
 * @param[in] _group  the group's id.
 * @return the names.
 */
std::vector<std::string>
locals_in(
    const DResolution&              _res,
    const std::vector<std::size_t>& _order,
    int                             _group
)
{
    std::vector<std::string> out;

    // each row, in the order
    for (std::size_t each : _order)
    {
        // in the group
        if (_res.rows[each].parent == _group)
        {
            out.push_back(_res.rows[each].local);
        }
    }

    return out;
}

/**
 * @brief Whether an order holds a tree, read down: every row once, each after
 *        the group it is in, and none deeper than one more than the row before
 *        it.
 *
 * @param[in] _res    the resolution whose rows the order places.
 * @param[in] _order  the order, as indices into the resolution's rows.
 * @return `true` if the order is depth first.
 */
bool
depth_first(
    const DResolution&              _res,
    const std::vector<std::size_t>& _order
)
{
    // not as many as the rows
    if (_order.size() != _res.rows.size())
    {
        return false;
    }

    std::vector<int> place(_res.rows.size(),
                           -1);

    // each place in the order
    for (std::size_t i = 0; i < _order.size(); ++i)
    {
        // a row past the rows, or one placed before
        if ( (_order[i] >= place.size()) ||
             (place[_order[i]] >= 0) )
        {
            return false;
        }

        place[_order[i]] = static_cast<int>(i);
    }

    // each row, in the order
    for (std::size_t i = 0; i < _order.size(); ++i)
    {
        const DResolvedRow& here = _res.rows[_order[i]];

        // deeper than one more than the row before
        if ( (i > 0) &&
             (here.depth > _res.rows[_order[i - 1]].depth + 1) )
        {
            return false;
        }

        // in a group
        if (here.parent != 0)
        {
            const auto group = _res.index.find(here.parent);

            // the group not there, or placed at or after the row
            if ( (group == _res.index.end()) ||
                 (place[group->second] >= static_cast<int>(i)) )
            {
                return false;
            }
        }
    }

    return true;
}

/**
 * @brief Tests the order rows are shown in.
 *
 * A sheet's rows in the order the grid and the tree show them: the sheet's own,
 * or each group's rows sorted - groups first, by name; a row the key says
 * nothing of after those it does, whichever way; rows the key cannot tell apart
 * as the sheet has them - and kept in a file. And what each cell shows: the
 * grid's settings, as the rules over its rows and bits change them - a group's
 * rows, a run of bits, a region of both; the last rule winning; shown in one
 * place only; back as the grid shows the rest - kept in a file; and a rule
 * whose rows have all gone, gone with them.
 *
 * Tests the following:
 * - the sheet's own order is the resolution's
 * - by name: groups first, then each group's rows, either way
 * - by value, the largest first; a row with no value after those with one,
 *   whichever way
 * - by lowest bit
 * - the order kept in a file, and the header in the sheet's order still
 * - a cell: the grid's own at first; digits in a group's rows, no colour in a
 *   run of bits, a region's run
 * - a later rule wins; a region set again is the last rule; a colour in one row
 *   only; back as the grid shows the rest
 * - the rules kept in a file, each as it was
 * - a rule whose rows have gone, gone with them
 */
void
sorted_and_shown()
{
    DSheet            s       = make_example("uart_cr");
    const DResolution res     = resolve(s);
    const int         en      = res.by_full.at("UART_CR_EN");
    const int         top     = res.find(en)->parent;
    const int         presets =
        res.find(res.by_full.at("UART_CR_DEFAULT"))->parent;

    // the sheet's own order
    std::vector<std::size_t> order = display_order(s,
                                                   res);
    bool                     own   = (order.size() == res.rows.size());

    // the order is the resolution's, row by row
    for (std::size_t i = 0;
         ( (own) &&
           (i < order.size()) );
         ++i)
    {
        own = (order[i] == i);
    }

    D_BM_CHECK(own,
               "the sheet's own order is the resolution's");

    // by name: the groups, then each group's rows
    s.grid.sort_by = DSortKey::name;
    order          = display_order(s,
                                   res);

    D_BM_CHECK(depth_first(res,
                           order),
               "sorted, it is still the tree, read "
               "down");
    D_BM_CHECK(locals_in(res,
                         order,
                         0) ==
                   std::vector<std::string>({ "Baud", "Enables", "Format",
                                              "Presets" }),
               "groups by name");
    D_BM_CHECK(locals_in(res,
                         order,
                         top) ==
                   std::vector<std::string>({ "EN", "LOOPBACK", "RXEN",
                                              "TXEN" }),
               "and a group's rows by name");

    // by value, descending: a macro with no value last, either way
    s.grid.sort_by         = DSortKey::value;
    s.grid.sort_descending = true;
    order                  = display_order(s,
                                           res);

    D_BM_CHECK(locals_in(res,
                         order,
                         top) ==
                   std::vector<std::string>({ "LOOPBACK", "RXEN", "TXEN",
                                              "EN" }),
               "by value, the largest first");
    D_BM_CHECK(locals_in(res,
                         order,
                         presets).back() == "IS_ENABLED",
               "a row with no value after those with one");

    s.grid.sort_descending = false;
    order                  = display_order(s,
                                           res);
    D_BM_CHECK(locals_in(res,
                         order,
                         presets).back() == "IS_ENABLED",
               "whichever way they are sorted");

    // by lowest bit: the sheet's own order, here
    s.grid.sort_by = DSortKey::lowest;
    order          = display_order(s,
                                   res);
    D_BM_CHECK(locals_in(res,
                         order,
                         top) ==
                   std::vector<std::string>({ "EN", "TXEN", "RXEN",
                                              "LOOPBACK" }),
               "by lowest bit");

    // kept in a file, and the header in the sheet's order still
    s.grid.sort_by         = DSortKey::short_name;
    s.grid.sort_descending = true;

    DSheet      back;
    std::string error;

    D_BM_CHECK(( (load_sheet(save_sheet(s),
                             back,
                             error))                          &&
                 (back.grid.sort_by == DSortKey::short_name)  &&
                 (back.grid.sort_descending) ),
               "the order is kept in a file");

    const DGenerated code = generate(s,
                                     res,
                                     "2026.10.18");

    D_BM_CHECK(code.text.find("UART_CR_EN ") < code.text.find("UART_CR_TXEN "),
               "and the header keeps the sheet's");

    // what a cell shows
    DSheet            d      = make_example("uart_cr");
    const DResolution dres   = resolve(d);
    const int         txen   = dres.by_full.at("UART_CR_TXEN");
    const int         group  = dres.find(dres.by_full.at("UART_CR_EN"))->parent;
    const int         parity = dres.by_full.at("UART_CR_PARITY");
    const int         first  = dres.by_full.at("UART_CR_EN");

    // at: what a row's cell for a bit shows
    auto at = [&d](int _id,
                   int _bit)
    {
        return shown_at(d.grid,
                        rules_over(d.grid,
                                   lineage(d,
                                           _id)),
                        _bit,
                        _bit);
    };

    D_BM_CHECK(( (!at(first,
                      0).digits)  &&
                 (at(first,
                     0).names)    &&
                 (at(first,
                     0).colour) ),
               "at first, the grid's own: no digits; names and colours");

    set_shown(d.grid,
              { group },
              0,
              -1,
              DShownPart::digits,
              1,
              false);
    D_BM_CHECK(( (at(first,
                     0).digits)   &&
                 (at(txen,
                     20).digits)  &&
                 (!at(parity,
                      4).digits) ),
               "digits in a group's rows: every row in it, and no other");

    set_shown(d.grid,
              {},
              4,
              11,
              DShownPart::colour,
              0,
              false);
    D_BM_CHECK(( (!at(parity,
                      4).colour)   &&
                 (!at(first,
                      11).colour)  &&
                 (at(parity,
                     3).colour)    &&
                 (at(parity,
                     12).colour) ),
               "no colour in a run of bits, in every row");

    set_shown(d.grid,
              { txen },
              0,
              3,
              DShownPart::names,
              0,
              false);
    D_BM_CHECK(( (!at(txen,
                      1).names)  &&
                 (at(txen,
                     4).names)   &&
                 (at(first,
                     1).names) ),
               "a region: one row's run of bits");

    set_shown(d.grid,
              { txen },
              3,
              0,
              DShownPart::names,
              -1,
              false);
    D_BM_CHECK(( (!at(txen,
                      1).names) &&
                 (d.grid.rules.size() == 3) ),
               "another region - every bit - leaves it alone");

    set_shown(d.grid,
              { txen },
              0,
              3,
              DShownPart::names,
              -1,
              false);
    D_BM_CHECK(( (at(txen,
                     1).names) &&
                 (d.grid.rules.size() == 2) ),
               "back as the grid shows the rest: its rule gone");

    set_shown(d.grid,
              {},
              0,
              -1,
              DShownPart::digits,
              0,
              false);
    D_BM_CHECK(!at(first,
                   0).digits,
               "a later rule wins");

    set_shown(d.grid,
              { group },
              0,
              -1,
              DShownPart::digits,
              1,
              false);
    D_BM_CHECK(( (at(first,
                     0).digits)                     &&
                 (d.grid.rules.back().digits == 1)  &&
                 (d.grid.rules.back().rows == std::vector<int>({ group })) ),
               "set again, a region's setting is the last rule, and wins");

    set_shown(d.grid,
              { parity },
              0,
              -1,
              DShownPart::colour,
              1,
              true);
    D_BM_CHECK(( (!d.grid.show_colours)  &&
                 (at(parity,
                     31).colour)         &&
                 (!at(first,
                      0).colour)         &&
                 (!at(txen,
                      7).colour) ),
               "a colour shown in one row only");

    // kept in a file
    DSheet kept;

    D_BM_CHECK(( (load_sheet(save_sheet(d),
                             kept,
                             error))        &&
                 (!kept.grid.show_colours)  &&
                 (kept.grid.rules.size() == d.grid.rules.size()) ),
               "the rules are kept in a file");

    bool alike = true;

    // each rule, against the one read back
    for (std::size_t i = 0;
         ( (alike) &&
           (i < d.grid.rules.size()) );
         ++i)
    {
        const DDisplayRule& a = d.grid.rules[i];
        const DDisplayRule& b = kept.grid.rules[i];

        alike = ( (a.rows == b.rows)      &&
                  (a.lsb == b.lsb)        &&
                  (a.msb == b.msb)        &&
                  (a.digits == b.digits)  &&
                  (a.names == b.names)    &&
                  (a.colour == b.colour) );
    }

    D_BM_CHECK(alike,
               "each as it was");

    // a rule's rows all gone: the rule goes too, never covering every row
    const std::size_t had = d.grid.rules.size();

    (void)remove_row(d,
                     parity);
    D_BM_CHECK(( (prune_rules(d) == 1) &&
                 (d.grid.rules.size() == had - 1) ),
               "a rule whose rows have gone goes with them");
    D_BM_CHECK(!at(first,
                   0).colour,
               "and covers no row it did not");

    return;
}

/**
 * @brief Tests the grid's special rows.
 *
 * The grid's probe and usage rows: one of each in a new sheet, pinned at the
 * bottom and hidden; another added just after one, placed as it is; moved -
 * pinned at the top, among the rows before a row or at a group's end, and in
 * their order; removed, the last of a kind hidden instead, its place kept;
 * anchors to rows gone let go of; and all of it kept in a file, a file from
 * before them opening with the two at the bottom.
 *
 * Tests the following:
 * - a new sheet's probe and usage rows, at the bottom, hidden
 * - another, just after the one it copies
 * - moved: to a group's end, and before a row; pinned at the top, in their
 *   order
 * - kept in a file, in their order and places
 * - one of two removed; the last of a kind hidden instead, its place kept
 * - a group gone: its special rows end the sheet's rows instead
 * - a file from before them opens with the two at the bottom
 */
void
special_rows()
{
    DSheet            s   = make_example("uart_cr");
    const DResolution res = resolve(s);
    const int         en  = res.by_full.at("UART_CR_EN");
    const int         top = res.find(en)->parent;
    DGridSettings&    g   = s.grid;

    D_BM_CHECK(( (g.specials.size() == 2)                        &&
                 (g.specials[0].kind == DSpecialKind::probe)     &&
                 (g.specials[1].kind == DSpecialKind::usage)     &&
                 (g.specials[0].place == DSpecialPlace::bottom)  &&
                 (g.specials[1].place == DSpecialPlace::bottom)  &&
                 (g.specials[0].id != g.specials[1].id)          &&
                 (!g.show_probe)                                 &&
                 (!g.show_usage)                                 &&
                 (!g.lines_past_rows) ),
               "a sheet has a probe and a usage row, at the bottom, hidden");

    const int probe = g.specials[0].id;
    const int usage = g.specials[1].id;

    // another, just after the one it copies
    const int again = add_special(g,
                                  DSpecialKind::usage,
                                  usage);

    D_BM_CHECK(( (g.specials.size() == 3)     &&
                 (g.specials[2].id == again)  &&
                 (again != probe)             &&
                 (again != usage)             &&
                 (g.specials[2].place == DSpecialPlace::bottom) ),
               "another usage row, just after the first, placed as it is");

    // moved: among the rows, at a group's end, and before a row; pinned at
    // the top, ahead of another in their order
    D_BM_CHECK(( (place_special(g,
                                usage,
                                DSpecialPlace::tree,
                                top,
                                0,
                                0))                                   &&
                 (find_special(g,
                               usage)->place == DSpecialPlace::tree)  &&
                 (find_special(g,
                               usage)->parent == top)                 &&
                 (find_special(g,
                               usage)->before == 0) ),
               "moved to the end of a group's rows");
    D_BM_CHECK(( (place_special(g,
                                again,
                                DSpecialPlace::tree,
                                top,
                                en,
                                0)) &&
                 (find_special(g,
                               again)->before == en) ),
               "and before a row");
    D_BM_CHECK(( (place_special(g,
                                probe,
                                DSpecialPlace::top,
                                5,
                                7,
                                again))                              &&
                 (find_special(g,
                               probe)->place == DSpecialPlace::top)  &&
                 (find_special(g,
                               probe)->parent == 0)                  &&
                 (find_special(g,
                               probe)->before == 0)                  &&
                 (g.specials[1].id == probe) ),
               "pinned at the top, anchored to no row, ahead of another");

    // kept in a file
    DSheet      loaded;
    std::string error;

    g.show_usage      = true;
    g.lines_past_rows = true;

    D_BM_CHECK(( (load_sheet(save_sheet(s),
                             loaded,
                             error))                                     &&
                 (loaded.grid.specials.size() == 3)                      &&
                 (loaded.grid.show_usage)                                &&
                 (loaded.grid.lines_past_rows)                           &&
                 (loaded.grid.specials[0].place == DSpecialPlace::tree)  &&
                 (loaded.grid.specials[0].parent == top)                 &&
                 (loaded.grid.specials[1].place == DSpecialPlace::top)   &&
                 (loaded.grid.specials[1].kind == DSpecialKind::probe)   &&
                 (loaded.grid.specials[2].before == en) ),
               "kept in a file, in their order and places");

    // removed; the last of a kind is hidden, and keeps its place
    D_BM_CHECK(( (remove_special(g,
                                 again))   &&
                 (g.specials.size() == 2)  &&
                 (find_special(g,
                               again) == nullptr) ),
               "one of two usage rows removed");
    D_BM_CHECK(( (remove_special(g,
                                 usage))           &&
                 (g.specials.size() == 2)          &&
                 (!g.show_usage)                   &&
                 (find_special(g,
                               usage) != nullptr)  &&
                 (find_special(g,
                               usage)->parent == top) ),
               "the last is hidden instead, its place kept");

    // a group gone: its special rows let go of it
    (void)remove_row(s,
                     top);
    D_BM_CHECK(( (settle_specials(s))                                 &&
                 (find_special(g,
                               usage)->place == DSpecialPlace::tree)  &&
                 (find_special(g,
                               usage)->parent == 0) ),
               "a group gone, its special rows end the sheet's rows instead");

    // a file from before them: the two, at the bottom
    std::string       older = save_sheet(make_example("uart_cr"));
    const std::string key   = "\"specials\"";
    const std::size_t at    = older.find(key);

    D_BM_CHECK(at != std::string::npos,
               "a file names its special rows");

    // the key renamed, as in a file from before special rows
    if (at != std::string::npos)
    {
        older.replace(at,
                      key.size(),
                      "\"retired_key\"");
    }

    D_BM_CHECK(( (load_sheet(older,
                             loaded,
                             error))                                    &&
                 (loaded.grid.specials.size() == 2)                     &&
                 (loaded.grid.specials[0].kind == DSpecialKind::probe)  &&
                 (loaded.grid.specials[1].place == DSpecialPlace::bottom) ),
               "and a file from before them opens with the two at the bottom");

    return;
}

/**
 * @brief Tests a definition file's notes.
 *
 * An imported definition file's lines the preprocessor cannot read - a #define
 * that does not parse, an #endif with no #if - and what it only assumed - an
 * #if resting on a name nothing defines - each named by its line, kept with the
 * file it is in; what it reads still defines.
 *
 * Tests the following:
 * - a file's notes kept with it
 * - a #define that does not parse, and an #endif with no #if, named by their
 *   lines
 * - an #if resting on a name nothing defines, assumed
 * - the file mended: its notes gone
 */
void
definition_notes()
{
    DSheet            s = make_example("uart_cr");
    DDefinitionSource file;

    file.path = "flags.h";
    file.text = "// flags\n"
                "#define GOOD 1\n"
                "#define BAD(\n"
                "#if UNKNOWN_FLAG\n"
                "#define INSIDE 2\n"
                "#endif\n"
                "#endif\n"
                "int x;\n";
    s.definitions.push_back(file);

    const DResolution res = resolve(s);

    D_BM_CHECK(res.definition_notes.size() == 1,
               "a file's notes are kept with it");

    bool bad    = false;
    bool endif  = false;
    bool rested = false;

    // each note, by the line it starts with
    for (const std::string& each : res.definition_notes.front())
    {
        bad    = ( (bad) ||
                   (each.compare(0,
                                 7,
                                 "line 3:") == 0) );
        endif  = ( (endif) ||
                   (each.compare(0,
                                 7,
                                 "line 7:") == 0) );
        rested = ( (rested) ||
                   ( (each.compare(0,
                                   7,
                                   "line 4:") == 0) &&
                     (each.find("read as taken") != std::string::npos) ) );
    }

    D_BM_CHECK(bad,
               "a #define that does not parse is named by its line");
    D_BM_CHECK(endif,
               "and an #endif with no #if");
    D_BM_CHECK(rested,
               "and an #if resting on a name nothing defines, assumed");

    // the file edited: its notes follow
    s.definitions.front().text = "#define GOOD 1\n";

    const DResolution mended = resolve(s);

    D_BM_CHECK(( (mended.definition_notes.size() == 1) &&
                 (mended.definition_notes.front().empty()) ),
               "mended, it has none");

    return;
}

/**
 * @brief Tests rows tried before they are added.
 *
 * A row tried before it is added: named for its kind and made unique, a bit at
 * the lowest its group leaves free, and refused - the sheet unchanged - where
 * the window refuses it: nowhere to put it, a macro name that is no C
 * identifier, or another symbol's. Its issues go with it, not refused.
 *
 * Tests the following:
 * - a new bit is FLAG and a new group Group, made unique; a name no row has is
 *   kept
 * - the lowest bit the range leaves free
 * - the row added to a copy, which resolves with it; the sheet as it was
 * - refused: a macro name that is no C identifier, another symbol's, nowhere to
 *   put it
 * - an overlap said, not refused
 */
void
edits_tried()
{
    DSheet s = make_document("t",
                             8);

    D_BM_CHECK(fresh_name(s,
                          DRowKind::symbol,
                          DDefKind::bit) == "FLAG_2",
               "a new bit is FLAG, made unique");
    D_BM_CHECK(fresh_name(s,
                          DRowKind::group,
                          DDefKind::bit) == "Group",
               "a new group is Group");
    D_BM_CHECK(unique_name(s,
                           "X") == "X",
               "a name no row has is kept");

    const int range = range_choices(s).at(0);

    D_BM_CHECK(place_bit(s,
                         range) == 1,
               "the lowest bit the range leaves free");
    D_BM_CHECK(container_choices(s).size() == 2u,
               "the sheet's own rows, and the range");

    DTrial added = try_insert(s,
                              range,
                              -1,
                              symbol("NEXT",
                                     DDefKind::bit));

    D_BM_CHECK(( (added.refused.empty())             &&
                 (added.added != 0)                  &&
                 (find_row(added.result,
                           added.added) != nullptr)  &&
                 (added.named.by_full.count("NEXT") == 1u) ),
               "a row added to the copy, which resolves with it");
    D_BM_CHECK(find_row(s,
                        added.added) == nullptr,
               "the sheet as it was");

    DRow bad = symbol("9LIVES",
                      DDefKind::bit);

    D_BM_CHECK(try_insert(s,
                          0,
                          -1,
                          bad).refused ==
                   "'9LIVES' is not a C identifier",
               "a macro name that is no C identifier");
    D_BM_CHECK(try_insert(added.result,
                          0,
                          -1,
                          symbol("NEXT",
                                 DDefKind::bit))
                   .refused == "NEXT is already another symbol's name",
               "another symbol's macro name");
    D_BM_CHECK(try_insert(s,
                          999,
                          -1,
                          symbol("Y",
                                 DDefKind::bit)).refused ==
                   "there is no group or range to add it to",
               "nowhere to put it");

    DRow twice = symbol("TWICE",
                        DDefKind::bit);

    twice.bit = 0;

    const DTrial overlap = try_insert(s,
                                      range,
                                      -1,
                                      twice);

    D_BM_CHECK(( (overlap.refused.empty()) &&
                 (!overlap.issues.empty()) ),
               "an overlap said, not refused");

    return;
}

/**
 * @brief Tests rows changed.
 *
 * A row's fields replaced in a copy: its id, its place and its rows kept, its
 * name judged as an added row's; a change of kind, or a range that holds rows
 * made a bit, refused.
 *
 * Tests the following:
 * - the fields replaced, the id kept, the copy resolved with them; the sheet as
 *   it was
 * - refused: another symbol's name, a symbol made another kind, a range that
 *   holds rows made a bit, a row the sheet does not have
 */
void
edits_changed()
{
    DSheet            s      = make_example("uart_cr");
    const DResolution named  = resolve(s);
    const int         en     = named.by_full.at("UART_CR_EN");
    const int         parity = named.by_full.at("UART_CR_PARITY");
    DRow              moved  = *find_row(s,
                                         en);

    moved.bit  = 20;
    moved.note = "moved";

    const DTrial changed = try_change(s,
                                      en,
                                      moved);
    const DRow*  now     = find_row(changed.result,
                                    en);

    D_BM_CHECK(( (changed.refused.empty())  &&
                 (changed.added == en)      &&
                 (now != nullptr)           &&
                 (now->bit == 20)           &&
                 (now->note == "moved") ),
               "the row's fields replaced, its id kept");
    D_BM_CHECK(value_of(changed.named,
                        "UART_CR_EN") == (1u << 20),
               "and the copy resolved with them");
    D_BM_CHECK(find_row(s,
                        en)->bit != 20,
               "the sheet as it was");

    DRow renamed = *find_row(s,
                             en);

    renamed.name = "TXEN";
    D_BM_CHECK(try_change(s,
                          en,
                          renamed).refused ==
                   "UART_CR_TXEN is already another symbol's name",
               "a name another symbol has");

    DRow grouped = *find_row(s,
                             en);

    grouped.kind = DRowKind::group;
    D_BM_CHECK(contains(try_change(s,
                                   en,
                                   grouped).refused,
                        "stays one"),
               "a symbol stays a symbol");

    DRow       flattened = *find_row(s,
                                     parity);
    const bool holds     = (!flattened.children.empty());

    flattened.def = DDefKind::bit;
    D_BM_CHECK(( (!holds) ||
                 (contains(try_change(s,
                                      parity,
                                      flattened).refused,
                           "holds rows")) ),
               "a range that holds rows stays a range");
    D_BM_CHECK(try_change(s,
                          99999,
                          moved).refused ==
                   "there is no such row to change",
               "a row the sheet does not have");

    return;
}

/**
 * @brief Tests the Edit menu's row edits.
 *
 * The row edits the window's Edit menu makes: duplicate, remove, a step up or
 * down, and a sort made the sheet's own order.
 *
 * Tests the following:
 * - a copy named with _COPY after, an id no row has passed over, and made
 *   unique
 * - two removed, and gone
 * - a step up; not past the first; not for a row the sheet does not have
 * - sorted by name, case folded, and made the sheet's own order; nothing to
 *   sort a second time; the sheet's own order is no sort
 */
void
edits_rows()
{
    DSheet s = make_document("t",
                             8);

    // three bits, out of order by name
    for (const char* const name : { "ZETA", "ALPHA", "MID" })
    {
        DRow made = symbol(name,
                           DDefKind::bit);

        made.bit = static_cast<int>(name[0] % 8);
        (void)insert_row(s,
                         0,
                         -1,
                         made);
    }

    const DResolution      before = resolve(s);
    const int              alpha  = before.by_full.at("ALPHA");
    const std::vector<int> copies = duplicate_rows(s,
                                                   { alpha, 424242 });
    const DResolution      after  = resolve(s);

    D_BM_CHECK(( (copies.size() == 1u) &&
                 (after.by_full.count("ALPHA_COPY") == 1u) ),
               "a copy named with _COPY after, an id no row has passed over");
    D_BM_CHECK(( (duplicate_rows(s,
                                 { alpha }).size() == 1u) &&
                 (resolve(s).by_full.count("ALPHA_COPY_2") == 1u) ),
               "and made unique");
    D_BM_CHECK(remove_rows(s,
                           { copies.at(0), alpha }) == 2,
               "two removed");
    D_BM_CHECK(resolve(s).by_full.count("ALPHA") == 0u,
               "gone");

    const int zeta = resolve(s).by_full.at("ZETA");

    D_BM_CHECK(move_by(s,
                       zeta,
                       -1),
               "a step up");
    D_BM_CHECK(!move_by(s,
                        zeta,
                        -1),
               "not past the first");
    D_BM_CHECK(!move_by(s,
                        424242,
                        1),
               "not a row the sheet does not have");

    D_BM_CHECK(sort_rows(s,
                         DSortKey::name,
                         false) > 0,
               "sorted by name");

    std::vector<std::string> names;

    // the rows' names, in the sheet's order
    for (const DRow& each : s.root.children)
    {
        names.push_back(each.name);
    }

    D_BM_CHECK(names == std::vector<std::string>({ "ALPHA_COPY_2", "MID",
                                                   "root", "ZETA" }),
               "in the order a name sorts them, case folded");
    D_BM_CHECK(s.grid.sort_by == DSortKey::sheet,
               "the sheet's own order, now the sorted one");
    D_BM_CHECK(sort_rows(s,
                         DSortKey::name,
                         false) == 0,
               "nothing to sort a second time");
    D_BM_CHECK(sort_rows(s,
                         DSortKey::sheet,
                         false) == 0,
               "the sheet's own order is no sort");

    return;
}

/**
 * @brief Tests settings by their paths.
 *
 * Every setting by its path: its value as text, written back the same; a
 * choice's words, a flag's, an integer's bounds refused outside them; and the
 * preferences told from the sheet's own.
 *
 * Tests the following:
 * - every setting written back as its text says
 * - settings found by path, and only those
 * - a choice by its word; a word it does not take refused, the sheet as it was
 * - a flag in its words, any case
 * - an integer outside its bounds, refused with them
 * - a preference told from the sheet's own
 */
void
settings_by_path()
{
    const DSheet original = make_example("uart_cr");
    std::string  error;
    int          same     = 0;

    // each setting, set from its own text in a copy
    for (const DSheetSetting& each : sheet_settings())
    {
        DSheet            copy = original;
        const std::string text = setting_text(each,
                                              original);

        same += ( (set_setting(copy,
                               each,
                               text,
                               error)) &&
                  (setting_text(each,
                                copy) == text) ) ? 1 : 0;
    }

    D_BM_CHECK(same == static_cast<int>(sheet_settings().size()),
               "every setting written back as its text says it");

    const DSheetSetting* const level = find_sheet_setting("gen.level");
    const DSheetSetting* const lines = find_sheet_setting("grid.lines");
    const DSheetSetting* const every = find_sheet_setting("grid.major_every");
    DSheet                     s     = original;

    D_BM_CHECK(( (level != nullptr)  &&
                 (lines != nullptr)  &&
                 (every != nullptr)  &&
                 (find_sheet_setting("no.such") == nullptr) ),
               "settings found by path, and only those");
    D_BM_CHECK(( (set_setting(s,
                              *level,
                              "cpp17",
                              error)) &&
                 (s.gen.level == DStandard::cpp17) ),
               "a choice by its word");
    D_BM_CHECK(( (!set_setting(s,
                               *level,
                               "c13",
                               error)) &&
                 (s.gen.level == DStandard::cpp17) ),
               "a word it does not take, the sheet as it was");
    D_BM_CHECK(( (set_setting(s,
                              *lines,
                              "off",
                              error))  &&
                 (!s.grid.lines)       &&
                 (set_setting(s,
                              *lines,
                              "YES",
                              error))  &&
                 (s.grid.lines) ),
               "a flag in its words, any case");
    D_BM_CHECK(( (!set_setting(s,
                               *every,
                               "99",
                               error)) &&
                 (setting_values(*every) == "an integer from 2 to 32") ),
               "an integer outside its bounds, refused with them");
    D_BM_CHECK(( (is_preference("grid.lines")) &&
                 (!is_preference("sheet.title")) ),
               "how a sheet is drawn, a preference; its title, its own");

    return;
}

/**
 * @brief Tests a sheet file's values by their paths.
 *
 * Anything a sheet file holds, by its path: the paths, in the file's order; a
 * value read; a text, a flag, a number and an array written, each read back as
 * the file holds it; and what the file does not hold, a value of the wrong
 * form, and one the sheet does not keep, each refused, the sheet as it was.
 *
 * Tests the following:
 * - every path, members and elements, in the file's order
 * - a value by its path, and only where the file holds one
 * - a text, a flag, a number and an array written, each read back
 * - refused, the sheet as it was: a path the file does not hold, a flag in
 *   words JSON does not have, a number that is not one, a value the sheet does
 *   not keep
 */
void
settings_by_file_path()
{
    const DSheet                   original = make_example("uart_cr");
    const std::vector<std::string> paths    = sheet_file_paths(original);
    DSheet                         s        = original;
    DJsonValue                     value;
    std::string                    error;

    D_BM_CHECK(( (!paths.empty())                   &&
                 (paths.front() == "format")        &&
                 (has_path(paths,
                           "rows.0.rows.0.width"))  &&
                 (has_path(paths,
                           "generator.upper_hex")) ),
               "every path, members and elements, in the file's order");
    D_BM_CHECK(( (sheet_file_value(original,
                                   "rows.0.rows.0.width",
                                   value))          &&
                 (value.type == DJsonType::number)  &&
                 (!sheet_file_value(original,
                                    "rows.99",
                                    value))         &&
                 (!sheet_file_value(original,
                                    "title.x",
                                    value)) ),
               "a value by its path, and only where the file holds one");
    D_BM_CHECK(( (set_sheet_file_value(s,
                                       "rows.0.rows.0.name",
                                       "TXEN",
                                       error))  &&
                 (sheet_file_value(s,
                                   "rows.0.rows.0.name",
                                   value))      &&
                 (value.text == "TXEN") ),
               "a text, as it is");
    D_BM_CHECK(( (set_sheet_file_value(s,
                                       "generator.upper_hex",
                                       "false",
                                       error))       &&
                 (sheet_file_value(s,
                                   "generator.upper_hex",
                                   value))           &&
                 (value.type == DJsonType::boolean)  &&
                 (!value.flag) ),
               "a flag");
    D_BM_CHECK(( (set_sheet_file_value(s,
                                       "generator.word",
                                       "64",
                                       error))  &&
                 (sheet_file_value(s,
                                   "generator.word",
                                   value))      &&
                 (compact_json(value) == "64") ),
               "a number");
    D_BM_CHECK(( (set_sheet_file_value(s,
                                       "segments",
                                       "[]",
                                       error))  &&
                 (sheet_file_value(s,
                                   "segments",
                                   value))      &&
                 (compact_json(value) == "[]") ),
               "an array, as JSON");

    const DSheet before = s;

    D_BM_CHECK(( (!set_sheet_file_value(s,
                                        "rows.0.wide",
                                        "1",
                                        error)) &&
                 (error == "a sheet file holds no such path") ),
               "a path the file does not hold");
    D_BM_CHECK(( (!set_sheet_file_value(s,
                                        "generator.upper_hex",
                                        "maybe",
                                        error)) &&
                 (error == "'maybe' is not true or false") ),
               "a flag in words JSON does not have");
    D_BM_CHECK(( (!set_sheet_file_value(s,
                                        "rows.0.rows.0.width",
                                        "wide",
                                        error)) &&
                 (error == "'wide' is not a number") ),
               "a number that is not one");
    D_BM_CHECK(( (!set_sheet_file_value(s,
                                        "generator.language",
                                        "klingon",
                                        error)) &&
                 (error == "a sheet does not keep 'klingon' there") ),
               "a value the sheet does not keep");
    D_BM_CHECK(sheet_file_paths(s) == sheet_file_paths(before),
               "each refused, the sheet as it was");

    return;
}

/**
 * @brief Tests the self-test written for a header.
 *
 * A header's self-test: it includes the header by the name given, says who
 * wrote it, and checks every macro.
 *
 * Tests the following:
 * - the header, by the name given
 * - who wrote it
 * - a value, and a field's macros
 */
void
self_test_written()
{
    const DSheet      s    = make_example("rgb565");
    const DResolution done = resolve(s);
    const std::string text = self_test(s,
                                       done,
                                       "pixel.h");

    D_BM_CHECK(contains(text,
                        "#include \"pixel.h\""),
               "the header, by the name given");
    D_BM_CHECK(contains(text,
                        "written by bitwisedom"),
               "who wrote it");
    D_BM_CHECK(( (contains(text,
                           "(RGB565_MAGENTA) == 0xF81FUL")) &&
                 (contains(text,
                           "RGB565_R_SET(0, 0x1FUL) == 0xF800UL")) ),
               "a value, and a field's macros");

    return;
}


//==============================================================================
// 3.  THE SUITE
//==============================================================================

// sections
//   constant: the suite's sections, in the order they run.
const struct dj_test_case_spec sections[] =
{
    { "bits_masks_and_runs",
      "bits: masks and runs",
      section<bits_masks_and_runs>,
      0 },
    { "bits_movement",
      "bits: movement",
      section<bits_movement>,
      0 },
    { "bits_encodings",
      "bits: encodings",
      section<bits_encodings>,
      0 },
    { "bits_parsing",
      "bits: parsing and formatting",
      section<bits_parsing>,
      0 },
    { "bits_wide",
      "bits: wide values",
      section<bits_wide>,
      0 },
    { "expressions_evaluate",
      "expressions: evaluate",
      section<expressions_evaluate>,
      0 },
    { "expressions_print",
      "expressions: print as C",
      section<expressions_print>,
      0 },
    { "resolve_names_and_values",
      "resolve: names and values",
      section<resolve_names_and_values>,
      0 },
    { "nested_ranges_and_symbolic_defines",
      "ranges: nesting and defines",
      section<nested_ranges_and_symbolic_defines>,
      0 },
    { "resolve_issues",
      "resolve: issues",
      section<resolve_issues>,
      0 },
    { "tree_operations",
      "sheet: tree operations",
      section<tree_operations>,
      0 },
    { "groups_opened_and_closed",
      "sheet: groups opened, closed",
      section<groups_opened_and_closed>,
      0 },
    { "operations_values",
      "ops: values and flow",
      section<operations_values>,
      0 },
    { "operations_preview_and_apply",
      "ops: preview and apply",
      section<operations_preview_and_apply>,
      0 },
    { "generator_macros",
      "codegen: macros",
      section<generator_macros>,
      0 },
    { "generator_levels",
      "codegen: levels and forms",
      section<generator_levels>,
      0 },
    { "files_round_trip",
      "files: round trip",
      section<files_round_trip>,
      0 },
    { "history_steps",
      "history: steps",
      section<history_steps>,
      0 },
    { "examples_clean",
      "examples: clean",
      section<examples_clean>,
      0 },
    { "cenv_expansion",
      "cenv: expansion",
      section<cenv_expansion>,
      0 },
    { "cenv_evaluation",
      "cenv: evaluation",
      section<cenv_evaluation>,
      0 },
    { "cenv_directives_and_names",
      "cenv: directives and names",
      section<cenv_directives_and_names>,
      0 },
    { "resolve_macros_as_c",
      "resolve: macros as C",
      section<resolve_macros_as_c>,
      0 },
    { "import_the_attachment",
      "import: the attachment",
      section<import_the_attachment>,
      0 },
    { "import_and_merge",
      "import: and merge",
      section<import_and_merge>,
      0 },
    { "generator_macro_layout",
      "codegen: macro layout",
      section<generator_macro_layout>,
      0 },
    { "generator_wide",
      "codegen: wide sheets",
      section<generator_wide>,
      0 },
    { "exchange_json",
      "files: bitfields and exports",
      section<exchange_json>,
      0 },
    { "files_new_fields",
      "files: new fields",
      section<files_new_fields>,
      0 },
    { "files_new_document",
      "files: a new document",
      section<files_new_document>,
      0 },
    { "files_names_by",
      "files: symbols by",
      section<files_names_by>,
      0 },
    { "rename_and_references",
      "rename: and its references",
      section<rename_and_references>,
      0 },
    { "colours_and_schemes",
      "colours: themes and schemes",
      section<colours_and_schemes>,
      0 },
    { "sorted_and_shown",
      "sheet: sorted, and shown",
      section<sorted_and_shown>,
      0 },
    { "special_rows",
      "sheet: special rows",
      section<special_rows>,
      0 },
    { "definition_notes",
      "files: definition files read",
      section<definition_notes>,
      0 },
    { "edits_tried",
      "edit: rows tried",
      section<edits_tried>,
      0 },
    { "edits_changed",
      "edit: rows changed",
      section<edits_changed>,
      0 },
    { "edits_rows",
      "edit: rows copied, moved",
      section<edits_rows>,
      0 },
    { "settings_by_path",
      "settings: by path",
      section<settings_by_path>,
      0 },
    { "settings_by_file_path",
      "settings: by a file's path",
      section<settings_by_file_path>,
      0 },
    { "self_test_written",
      "self-test: written",
      section<self_test_written>,
      0 }
};

// blocks
//   constant: the suite's one block.
const struct dj_test_block_spec blocks[] =
{
    { "model",
      "the model: bits, sheets, the generator, files, edits and settings",
      sections,
      sizeof(sections) / sizeof(sections[0]),
      NULL,
      NULL,
      NULL,
      NULL }
};

// module
//   constant: the suite, as a module of DTest's C face.
const struct dj_test_module_spec module =
{
    "bitwisedom",
    "bitwisedom's model (inc/djinterp/tools/bitwisedom)",
    blocks,
    1u,
    NULL,
    NULL
};

}  // anonymous namespace

/**
 * @brief Runs the suite's one module, as the command line asks.
 *
 * @param[in]     _argc  the argument count.
 * @param[in,out] _argv  the arguments.
 * @return the suite's status: DTest's exit status.
 */
int
main(
    int    _argc,
    char** _argv
)
{
    static const struct dj_test_module_spec* const modules[] =
    {
        &module
    };

    return d_test_run_modules(_argc,
                              _argv,
                              "bitwisedom: the model",
                              modules,
                              1u);
}
