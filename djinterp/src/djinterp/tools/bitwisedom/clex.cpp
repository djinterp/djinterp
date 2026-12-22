/*******************************************************************************
* djinterp [tools]                                                      clex.cpp
*
* C and C++ text as tokens: djinterp's scanners and literal decoder, behind
* values that own their spelling.
*   djinterp's lexer headers are C and declare their functions without the
* extern "C" guards its diagnostic header has, so they are included inside
* one here. Their diagnostics reach a sink with no storage and a hook, which
* turns each error into text as it is raised.
*
*
* requires:  C++17 <--> C++26
* path:      /src/djinterp/tools/bitwisedom/clex.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.09
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/tools/bitwisedom/clex.hpp"  // corresponding header

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cctype>       // std::isdigit, std::isxdigit
#include <cstddef>      // std::size_t
#include <string>       // std::string, std::to_string
#include <string_view>  // std::string_view
#include <utility>      // std::move
#include <vector>       // std::vector
// djinterp - C headers, without guards of their own
extern "C"
{
#include "../../../../inc/djinterp/modules/parse/c/lang/c/lex_c.h"  // d_lex_c_create
#include "../../../../inc/djinterp/modules/parse/c/lang/cpp/lex_cpp.h"  // d_lex_cpp_create
#include "../../../../inc/djinterp/modules/parse/c/lex/lex_literal.h"  // d_lex_literal_decode
}

// re_std
#include "../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t

namespace bitwisedom
{

namespace
{

// DHeard
//   struct: what a diagnostic hook was told: every error as
// "line:column: message", and the first error and warning alone.
struct DHeard
{
    std::vector<std::string> errors;
    std::string              first_error;
    std::string              first_warning;
};

}  // anonymous namespace

}  // namespace bitwisedom

// the hook djinterp calls, with C's linkage and this unit's alone
extern "C"
{

/**
 * @brief Hears the C lexer's diagnostics.
 *
 * @note An error is kept with its line and column, and the first error's and
 *       the first warning's words are kept apart, for a caller that says one.
 *
 * @param[in,out] _context     the DHeard the sink tells.
 * @param[in]     _sink        the sink.
 * @param[in]     _diagnostic  the diagnostic.
 *
 * The C lexer's diagnostic hook: an error is kept with its line and column, and
 * the first error's and the first warning's words are kept apart, for a caller
 * that says one.
 */
static
void
bitwisedom_clex_hook(
    void*                             _context,
    const struct dj_parse_diag_sink*  _sink,
    const struct dj_parse_diagnostic* _diagnostic
)
{
    (void)_sink;

    bitwisedom::DHeard& into = *static_cast<bitwisedom::DHeard*>(_context);
    const std::string   text = d_lex_error_text(_diagnostic->code);

    // an error: kept with its place
    if (_diagnostic->severity >= D_PARSE_SEVERITY_ERROR)
    {
        into.errors.push_back(std::to_string(_diagnostic->span.line) + ":" +
                              std::to_string(_diagnostic->span.column) +
                              ": " + text);

        // the first error, kept apart
        if (into.first_error.empty())
        {
            into.first_error = text;
        }
    }
    else if ( (_diagnostic->severity == D_PARSE_SEVERITY_WARNING) &&
              (into.first_warning.empty()) )
    {
        into.first_warning = text;
    }

    return;
}

}  // extern "C"

namespace bitwisedom
{

namespace
{

/**
 * @brief Makes a sink that stores nothing and tells a DHeard everything.
 *
 * @param[out]    _sink   receives the sink.
 * @param[in,out] _heard  what is told.
 *
 * a sink that stores nothing and tells _heard everything.
 */
void
listen(
    struct dj_parse_diag_sink& _sink,
    DHeard&                    _heard
)
{
    d_parse_diag_sink_init(&_sink,
                           nullptr,
                           0u,
                           nullptr,
                           0u);
    d_parse_diag_sink_hook(&_sink,
                           &bitwisedom_clex_hook,
                           &_heard);

    return;
}

/**
 * @brief Takes a djinterp kind as the expander's class.
 *
 * @param[in] _kind  the kind.
 * @return the class.
 */
DCClass
class_of(
    int _kind
)
{
    // the kinds the expander tells apart
    switch (_kind)
    {
        case D_TOKEN_IDENTIFIER:  return DCClass::identifier;
        case D_TOKEN_NUMBER:      return DCClass::number;
        case D_TOKEN_CHARACTER:   return DCClass::character;
        case D_TOKEN_STRING:      return DCClass::string;
        case D_TOKEN_HEADER_NAME: return DCClass::string;
        case D_TOKEN_RAW_STRING:  return DCClass::string;
        case D_TOKEN_COMMENT:     return DCClass::comment;
        default:                  break;
    }

    // any punctuator
    if (d_token_is_punctuator(_kind))
    {
        return DCClass::punctuator;
    }

    // keywords are never resolved here, but a keyword is a name
    if (d_token_is_keyword(_kind))
    {
        return DCClass::identifier;
    }

    return DCClass::other;
}

/**
 * @brief Makes a scanner over a source at a language level.
 *
 * @param[in] _source   the source; it must outlive the scanner.
 * @param[in] _level    the level; C++ levels make a C++ scanner.
 * @param[in] _options  the scanner's D_LEX_* options.
 * @return the scanner, which the caller destroys, or `nullptr` when it could
 *         not be made.
 */
struct dj_lexer*
lexer_for(
    const struct dj_source* _source,
    DStandard               _level,
    unsigned                _options
)
{
    const unsigned year = lex_level(_level);

    return cpp_level(_level) ? d_lex_cpp_create(_source,
                                                year,
                                                _options)
                             : d_lex_c_create(_source,
                                              year,
                                              _options);
}

/**
 * @brief Says how many characters of an integer's spelling are its base's
 *        prefix.
 *
 * @param[in] _text  the spelling.
 * @param[in] _base  the base.
 * @return how many.
 */
std::size_t
prefix_length(
    const std::string& _text,
    unsigned           _base
)
{
    // 0x or 0b before a hexadecimal or binary number
    if ( (_text.size() >= 2)  &&
         (_text[0] == '0')    &&
         ( (_base == 16) ||
           (_base == 2) ) )
    {
        return 2;
    }

    // an octal number's prefix
    if ( (_base == 8)         &&
         (_text.size() >= 2)  &&
         (_text[0] == '0') )
    {
        // C2y's 0o prefix, or the plain leading zero
        return ( (_text[1] == 'o') ||
                 (_text[1] == 'O') ) ? 2u : 1u;
    }

    return 0;
}

/**
 * @brief Reads how an integer literal is written.
 *
 * @param[in]     _text       the spelling.
 * @param[in]     _suffix_at  where its suffix begins.
 * @param[in,out] _out        the literal.
 *
 * How an integer literal is written: how many digits it has, whether a
 * hexadecimal one has upper- or lower-case digits, and whether its suffix is
 * upper-case. Its digits run from past its base's prefix to _suffix_at.
 */
void
read_spelling(
    const std::string& _text,
    std::size_t        _suffix_at,
    DCLiteral&         _out
)
{
    const std::size_t prefix = prefix_length(_text,
                                             _out.base);

    // the digits, and whether a hexadecimal one is upper-case
    for (std::size_t i = prefix; i < _suffix_at; ++i)
    {
        const char each = _text[i];

        // a digit
        if (std::isxdigit(static_cast<unsigned char>(each)))
        {
            ++_out.digits;
            _out.upper_hex = ( (_out.upper_hex) ||
                               ( (each >= 'A') &&
                                 (each <= 'F') ) );
            _out.lower_hex = ( (_out.lower_hex) ||
                               ( (each >= 'a') &&
                                 (each <= 'f') ) );
        }
    }

    // the suffix, and whether it is upper-case
    for (std::size_t i = _suffix_at; i < _text.size(); ++i)
    {
        _out.upper_suffix = ( (_out.upper_suffix)  ||
                              (_text[i] == 'U')    ||
                              (_text[i] == 'L') );
    }

    return;
}

}  // anonymous namespace

/*
lex_level
  Each level as the lexer's year for it.
*/
unsigned
lex_level(
    DStandard _level
)
{
    // each level's year
    switch (_level)
    {
        case DStandard::c99:   return D_LEX_C99;
        case DStandard::c11:   return D_LEX_C11;
        case DStandard::c17:   return D_LEX_C17;
        case DStandard::c23:   return D_LEX_C23;
        case DStandard::cpp98: return D_LEX_CPP98;
        case DStandard::cpp11: return D_LEX_CPP11;
        case DStandard::cpp14: return D_LEX_CPP14;
        case DStandard::cpp17: return D_LEX_CPP17;
        case DStandard::cpp20: return D_LEX_CPP20;
        case DStandard::cpp23: return D_LEX_CPP23;
    }

    return D_LEX_C99;
}

/*
cpp_level
  The C++ levels follow the C ones in DStandard.
*/
bool
cpp_level(
    DStandard _level
)
{
    return (_level >= DStandard::cpp98);
}

/*
lex_c
  A text's tokens, every one. The scanner borrows the text, so each token's
spelling is copied out as it is read: from the text itself when nothing was
rewritten in it, otherwise as djinterp spells it, splices removed.
*/
DCLexed
lex_c(
    std::string_view _text,
    DStandard        _level,
    bool             _comments
)
{
    DCLexed out;

    // nothing to scan
    if (_text.empty())
    {
        return out;
    }

    // filled before it is read
    struct dj_source source;
    d_source_init(&source,
                  _text.data(),
                  _text.size(),
                  "bitwisedom");

    // offsets are the source's, which starts past a byte-order mark
    const std::size_t      skipped =
        static_cast<std::size_t>(source.text - _text.data());
    struct dj_lexer* const lexer   =
        lexer_for(&source,
                  _level,
                  _comments ? D_LEX_OPT_EMIT_COMMENTS : D_LEX_OPT_NONE);

    // the scanner could not be made
    if (lexer == nullptr)
    {
        out.errors.push_back("1:1: the scanner could not start");

        return out;
    }

    DHeard errors;
    // filled before they are read
    struct dj_parse_diag_sink sink;
    struct dj_token           token;
    std::vector<char>         buffer;

    listen(sink,
           errors);
    d_lex_set_diagnostics(lexer,
                          &sink);

    // the flags that make a token's bytes differ from its spelling
    const unsigned rewritten = D_TOKEN_FLAG_SPLICED  |
                               D_TOKEN_FLAG_TRIGRAPH |
                               D_TOKEN_FLAG_UCN;

    // each token
    while (d_lex_next(lexer,
                      &token))
    {
        DCToken made;
        made.kind       = class_of(token.kind);
        made.flags      = token.flags;
        made.offset     = skipped + token.span.offset;
        made.length     = token.span.length;
        made.line       = static_cast<int>(token.span.line);
        made.column     = static_cast<int>(token.span.column);
        made.end_line   = static_cast<int>(token.end_line);
        made.end_column = static_cast<int>(token.end_column);

        const char* const primary = d_token_spelling(token.kind);

        // a punctuator, spelled as the lexer spells it
        if ( (made.kind == DCClass::punctuator) &&
             (primary != nullptr) )
        {
            made.text = primary;
        }
        else if ((token.flags & rewritten) != 0)
        {
            const std::size_t need = d_token_spell(lexer,
                                                   &token,
                                                   nullptr,
                                                   0);

            buffer.assign(need + 1,
                          '\0');
            (void)d_token_spell(lexer,
                                &token,
                                buffer.data(),
                                buffer.size());
            made.text.assign(buffer.data(),
                             need);
        }
        else
        {
            made.text.assign(source.text + token.span.offset,
                             token.span.length);
        }

        out.tokens.push_back(std::move(made));
    }

    d_lex_set_diagnostics(lexer,
                          nullptr);
    d_lex_destroy(lexer);
    out.errors = std::move(errors.errors);

    return out;
}

/*
spelled
  A placemarker spells nothing; a token that had whitespace before it in the
source has one space before it, unless it is the first.
*/
std::string
spelled(
    const std::vector<DCToken>& _tokens
)
{
    std::string out;

    // each token
    for (std::size_t i = 0; i < _tokens.size(); ++i)
    {
        const DCToken& each = _tokens[i];

        // a placemarker spells nothing
        if (each.kind == DCClass::placemarker)
        {
            continue;
        }

        // whitespace before it in the source: one space
        if ( (!out.empty()) &&
             (each.has(C_LEADING_SPACE)) )
        {
            out += ' ';
        }

        out += each.text;
    }

    return out;
}

/*
decode_literal
  djinterp's decoder reads a spelling against a token for its kind and its
place; a token made for the purpose serves, since the spelling here may be
one the expander pasted together rather than one read from a source. How an
integer is written - its digits and their case - is read_spelling's.
*/
DCLiteral
decode_literal(
    const DCToken& _token,
    DStandard      _level,
    DDataModel     _model
)
{
    DCLiteral out;

    // neither a number nor a character
    if ( (_token.kind != DCClass::number) &&
         (_token.kind != DCClass::character) )
    {
        out.error = "'" + _token.text + "' is not a literal";

        return out;
    }

    const unsigned year   = lex_level(_level);
    const auto     length = static_cast<re_std::uint32_t>(_token.text.size());

    struct dj_token token = {};
    token.kind        = (_token.kind == DCClass::number) ? D_TOKEN_NUMBER
                                                         : D_TOKEN_CHARACTER;
    token.span.length = length;
    token.span.line   = 1u;
    token.span.column = 1u;
    token.end_line    = 1u;
    token.end_column  = length + 1u;

    DHeard said;
    // filled before it is read
    struct dj_parse_diag_sink     sink;
    struct dj_lex_literal         literal = {};
    struct dj_lex_literal_context context = {};

    listen(sink,
           said);
    context.dialect = cpp_level(_level) ? d_lex_cpp_dialect(year)
                                        : d_lex_c_dialect(year);
    context.target  =
        d_lex_target_preset((_model == DDataModel::llp64) ? D_LEX_TARGET_WINDOWS
                                                          : D_LEX_TARGET_UNIX);
    context.sink    = &sink;

    out.ok          = d_lex_literal_decode(&context,
                                           &token,
                                           _token.text.data(),
                                           _token.text.size(),
                                           &literal);
    out.integer     = (literal.category == D_LEX_LITERAL_INTEGER);
    out.floating    = (literal.category == D_LEX_LITERAL_FLOATING);
    out.character   = (literal.category == D_LEX_LITERAL_CHARACTER);
    out.value       = literal.integer;
    out.base        = literal.base;
    out.is_unsigned = ((literal.suffix & D_LEX_SUFFIX_UNSIGNED) != 0);
    out.longs       = ((literal.suffix & D_LEX_SUFFIX_LONG_LONG) != 0) ? 2
                    : ((literal.suffix & D_LEX_SUFFIX_LONG) != 0)      ? 1
                                                                       : 0;
    out.size        = ((literal.suffix & D_LEX_SUFFIX_SIZE) != 0);
    out.bit_precise = ((literal.suffix & D_LEX_SUFFIX_BIT_PRECISE) != 0);
    out.user_suffix = ((literal.suffix & D_LEX_SUFFIX_USER) != 0);
    out.overflow    = ((literal.flags & D_LEX_LITERAL_FLAG_OVERFLOW) != 0);
    out.multichar   = ((literal.flags & D_LEX_LITERAL_FLAG_MULTICHAR) != 0);
    out.encoding    = literal.encoding;
    out.error       = said.first_error;
    out.warning     = said.first_warning;

    // not a literal, with no word as to why
    if ( (!out.ok) &&
         (out.error.empty()) )
    {
        out.error = "'" + _token.text + "' is not a literal this level reads";
    }

    // a character or a floating literal: nothing more to read
    if (!out.integer)
    {
        return out;
    }

    read_spelling(_token.text,
                  (literal.suffix_length > 0) ? literal.suffix_offset
                                              : _token.text.size(),
                  out);

    return out;
}

}  // namespace bitwisedom


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
