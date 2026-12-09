/*******************************************************************************
* djinterp [cpp][tools]                                                 cenv.hpp
*
* The define environment: macros, as the preprocessor expands them, and
* integer constant expressions, as C and C++ evaluate them.
*   A macro row's value is whatever its name comes to in C. Macros are
* written in terms of other macros - D_CODE_ARRAY_INDEX_HI is
* D_CODE_BLOCK_ARRAY | D_BYTE_BIT_R(4, 1), and D_BYTE_BIT_R is built on
* D_UINT_CAST - so the value comes from an environment of definitions:
* the standard headers' (stdint.h, limits.h, stdbool.h), the sheet's own
* environment text, every macro row of the sheet, and the sheet's other
* symbols, which the environment asks for by name.
*   EXPANSION is the standard's, by Prosser's algorithm: hide sets, so a
* macro is never replaced within its own replacement; arguments expanded
* before substitution, except beside # and ##; placemarkers for empty
* arguments; __VA_ARGS__, __VA_OPT__ (C23 and C++20), and the `, ##
* __VA_ARGS__` every compiler accepts. Every token remembers the invocation
* it came out of, so a problem deep in an expansion is reported as where it
* happened: "D_BYTE_BIT_R(3, 0): shift count -4 is negative".
*   EVALUATION is typed. Literals take the types C gives them, casts and the
* fixed-width typedefs convert, and every operator applies the integer
* promotions and the usual arithmetic conversions of the sheet's language,
* level and data model. Undefined behaviour - a negative or too-wide shift,
* signed overflow, division by zero - is found and reported, and leaves no
* value; implementation-defined behaviour is noted, with the value every
* mainstream compiler gives. Unevaluated operands (the branch of ?: not
* taken, the right of a decided && or ||, sizeof's) are typed but not
* evaluated, so their problems are not problems.
*   NOTHING HERE THROWS.
*
* HOW TO USE
* ----------
*   Make a DCEnv at the sheet's DCSettings, define each macro in order - the
* sheet's environment text and its macro rows among them - then evaluate a text
* as an integer constant expression, with a DCScope for the names beyond the
* macros, or as an #if condition: each answers a DCResult, its value and type or
* why there is none, with its diagnostics. expand shows an expansion, lint
* checks a definition, and constant_value types a literal as C does.
*
* OPTIONS
* -------
*   The language, level and data model (DCSettings) and whether the standard
* headers' definitions come first, when the environment is made; the scope at
* each evaluation.
*
* CONFIGURATION
* -------------
*   None of its own. Below C++17 the file is empty rather than an error
* (D_ENV_LANG_IS_CPP17_OR_HIGHER), as every header of bitwisedom's is.
*
*
* path:      /inc/djinterp/tools/bitwisedom/cenv.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.09
*                                                            revised: 2026.10.10
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VALUES
    ------
    1.  DCType
         1.  DCType
    2.  DCValue
         1.  DCValue
    3.  Diagnostics and results
         1.  DCLevel
         2.  DCProblem
         3.  DCDiagnostic
         4.  DCResult
2.  MACROS
    ------
    1.  DCMacro
         1.  DCMacro
    2.  DCSettings and DCScope
         1.  DCSettings
         2.  DCLookup
         3.  DCScope
3.  THE ENVIRONMENT
    ---------------
    1.  DCEnv
         1.  DCEnv
    2.  Directives
         1.  DCBranches
4.  NAMES
    -----
    1.  Suggestions
*/

#ifndef DJINTERP_TOOLS_BITWISEDOM_CENV_HPP
#define DJINTERP_TOOLS_BITWISEDOM_CENV_HPP 1

// FLOOR: below C++17 this file is empty, rather than an error.
#include "djinterp/env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <functional>   // std::function
#include <map>          // std::map
#include <memory>       // std::shared_ptr
#include <string>       // std::string
#include <string_view>  // std::string_view
#include <utility>      // std::pair
#include <vector>       // std::vector
// djinterp
#include "djinterp/cpp/djinterp.hpp"  // framework root
// bitwisedom
#include "./bits.hpp"   // DU64, DI64
#include "./clex.hpp"   // DCToken
#include "./sheet.hpp"  // DStandard, DDataModel


namespace bitwisedom
{


//==============================================================================
// 1.  VALUES
//==============================================================================


// 1.1    DCType
//------------------------------------------------------------------------------
// 1.1.1
// DCType
//   struct: an integer type. `rank` orders the standard types - 0 bool, 1
// char, 2 short, 3 int, 4 long, 5 long long - and with the signedness and
// the width (the data model's) is all arithmetic needs. `name` is how the
// type was spelled, kept for messages: a uint64_t says uint64_t, not
// unsigned long long.
struct DCType
{
    int         rank      = 3;
    bool        is_signed = true;
    int         bits      = 32;
    std::string name      = "int";

    /**
     * @brief Says whether two types are the same: the same rank and signedness.
     *
     * @param[in] _other  the other type.
     * @return whether they are.
     */
    D_NODISCARD
    bool same(
        const DCType& _other
    ) const
    {
        return ( (rank == _other.rank) &&
                 (is_signed == _other.is_signed) );
    }
};

// 1.2    DCValue
//------------------------------------------------------------------------------
// 1.2.1
// DCValue
//   struct: a typed integer. `bits` holds the value in two's complement,
// sign-extended to 64 bits when the type is signed and zero-extended when it
// is not, so a signed value reads back with as_signed() and an unsigned one
// directly.
struct DCValue
{
    DCType type;
    DU64   bits = 0;

    /**
     * @brief Reads the value as a signed 64-bit integer.
     *
     * @return the value.
     */
    D_NODISCARD
    DI64 as_signed() const
    {
        return static_cast<DI64>(bits);
    }

    /**
     * @brief Says whether the value is negative: of a signed type, with its
     *        sign bit set.
     *
     * @return whether it is.
     */
    D_NODISCARD
    bool negative() const
    {
        return ( (type.is_signed) &&
                 (static_cast<DI64>(bits) < 0) );
    }
};

// 1.3    Diagnostics and results
//------------------------------------------------------------------------------
// 1.3.1
// DCLevel
//   enum: how much a diagnostic matters. A note is information - an
// implementation-defined conversion, say; a warning is a problem the C
// itself has, undefined behaviour above all; an error stops evaluation.
enum class DCLevel : int
{
    note = 0,
    warning,
    error
};

// 1.3.2
// DCProblem
//   enum: what kind of problem a diagnostic reports, for a caller that
// weighs some kinds differently.
enum class DCProblem : int
{
    none = 0,
    syntax,          // the text is not an expression
    undefined_name,  // a name nothing defines
    arguments,       // a macro invoked with the wrong number of arguments
    expansion,       // ## made no token; a recursion; too much expansion
    not_integer,     // a string, a floating value, a pointer
    undefined,       // undefined behaviour
    implementation,  // implementation-defined behaviour
    style            // legal, but likely not what was meant
};

// 1.3.3
// DCDiagnostic
//   struct: one thing evaluation found. `chain` is the invocations it was
// found inside, innermost first, each as it was written -
// "D_BYTE_BIT_R(3, 0)"; `column` is where it stands in the evaluated text,
// when it stands there at all (0 otherwise).
struct DCDiagnostic
{
    DCLevel                  level   = DCLevel::error;
    DCProblem                problem = DCProblem::none;
    std::string              message;
    std::vector<std::string> chain;
    int                      line    = 0;
    int                      column  = 0;

    /**
     * @brief The message, prefixed with the chain of macros it came through.
     *
     * @return the text: "A(1) in B: message".
     */
    D_NODISCARD
    std::string text() const;
};

// 1.3.4
// DCResult
//   struct: what evaluating a text came to. `ok` means a value was found;
// it may still carry notes and warnings. `undefined_behaviour` means the
// evaluation met undefined behaviour, and then there is no value.
// `expansion` is the text after macro expansion; `unknown` every name left
// that nothing defines.
struct DCResult
{
    bool                      ok                  = false;
    DCValue                   value;
    bool                      undefined_behaviour = false;
    std::vector<DCDiagnostic> diagnostics;
    std::string               expansion;
    std::vector<std::string>  unknown;

    /**
     * @brief The first diagnostic of a level or above.
     *
     * @param[in] _level  the least level.
     * @return the diagnostic, or `nullptr` when there is none.
     */
    D_NODISCARD
    const DCDiagnostic* first(
        DCLevel _level
    ) const;
};


//==============================================================================
// 2.  MACROS
//==============================================================================


// 2.1    DCMacro
//------------------------------------------------------------------------------
// 2.1.1
// DCMacro
//   struct: one definition. `params` excludes the ellipsis; a variadic
// macro has `variadic` set and reaches its extra arguments as __VA_ARGS__
// (or, written `name...`, by that name). `body` is the replacement as
// written. `origin` says where the definition came from, for messages.
struct DCMacro
{
    std::string              name;
    bool                     function_like = false;
    std::vector<std::string> params;
    bool                     variadic      = false;
    std::string              variadic_name = "__VA_ARGS__";
    std::string              body;
    std::string              origin;

    // the body's tokens, read once at definition
    std::vector<DCToken>     tokens;
};

/**
 * @brief Reads a parameter list's text ("_bits, _value", "fmt, ...") into a
 *        macro.
 *
 * @param[in]     _text   the text; empty for no parameters.
 * @param[in,out] _macro  the macro, made function-like only by a list read
 *                        whole.
 * @param[out]    _error  receives why, when it is no list.
 * @return whether it is one: an empty name between commas, ... before the last,
 *         a name that is no identifier and a name given twice are refused.
 */
D_NODISCARD
bool
read_params(
    const std::string& _text,
    DCMacro&           _macro,
    std::string&       _error
);

/**
 * @brief Writes a macro's parameters as a list's text.
 *
 * @param[in] _macro  the macro.
 * @return the names joined with commas, the variadic part as ... or as its name
 *         followed by ...
 */
D_NODISCARD
std::string
params_text(
    const DCMacro& _macro
);

// 2.2    DCSettings and DCScope
//------------------------------------------------------------------------------
// 2.2.1
// DCSettings
//   struct: the language, its level and the target's data model.
struct DCSettings
{
    DStandard  level = DStandard::c99;
    DDataModel model = DDataModel::llp64;
};

// 2.2.2
// DCLookup
//   type: a name the environment has no macro for, offered to its owner. On
// success it sets the value and returns true; on failure it returns false,
// with an error when the name is known but has no value (a cycle, a row in
// error) and none when the name is not known at all.
using DCLookup = std::function<bool(const std::string& _name,
                                    DCValue&           _value,
                                    std::string&       _error)>;

// 2.2.3
// DCScope
//   struct: what an evaluation may look up beyond the macros: the lookup,
// and the names it knows, for suggestions when a name is misspelled.
struct DCScope
{
    DCLookup                 lookup;
    std::vector<std::string> names;
};


//==============================================================================
// 3.  THE ENVIRONMENT
//==============================================================================


// 3.1    DCEnv
//------------------------------------------------------------------------------
// 3.1.1
// DCEnv
//   class: a table of macros at a language, level and data model.
class DCEnv
{
public:
    /**
     * @brief Makes an environment.
     *
     * @param[in] _settings  the language, level and data model.
     * @param[in] _standard  whether to begin with what the standard headers
     *                       and the compiler define: <stdint.h>, <limits.h>,
     *                       <stdbool.h> (before C23), <stddef.h>'s NULL,
     *                       and __STDC_VERSION__ or __cplusplus.
     */
    explicit
    DCEnv(
        const DCSettings& _settings,
        bool              _standard = true
    );

    /**
     * @brief The language, level and data model the environment was made with.
     *
     * @return the settings, as given.
     */
    D_NODISCARD
    const DCSettings& settings() const;

    /**
     * @brief Defines a macro, replacing any definition of the same name.
     *
     * @param[in]  _macro  the definition; its body is scanned here.
     * @param[out] _error  why the definition is ill-formed: `#` before a
     *                     non-parameter, `##` at either end, a parameter
     *                     named twice.
     * @return `true` if it was defined; an ill-formed definition is not.
     */
    bool define(
        DCMacro      _macro,
        std::string& _error
    );

    /**
     * @brief Removes a macro's definition.
     *
     * @param[in] _name  the macro's name.
     * @return `true` if the name was defined.
     */
    bool undefine(
        const std::string& _name
    );

    /**
     * @brief The definition of a macro.
     *
     * @param[in] _name  the macro's name.
     * @return the definition, or `nullptr` when the name is not defined.
     */
    D_NODISCARD
    const DCMacro* find(
        const std::string& _name
    ) const;

    /**
     * @brief Says whether a macro is one of the standard headers' or the
     *        compiler's.
     *
     * @param[in] _name  the macro's name.
     * @return whether it is.
     */
    D_NODISCARD
    bool is_standard(
        const std::string& _name
    ) const;

    /**
     * @brief Lists every name defined, in the table's order.
     *
     * @return the names.
     */
    D_NODISCARD
    std::vector<std::string> names() const;

    /**
     * @brief Evaluates a text as an integer constant expression.
     *
     * @param[in] _text   the expression, macros and all.
     * @param[in] _scope  the names beyond the macros.
     * @return the value and its type, or why there is none.
     */
    D_NODISCARD
    DCResult evaluate(
        std::string_view _text,
        const DCScope&   _scope
    ) const;

    /**
     * @brief Evaluates a text as an #if condition.
     *
     * @note `defined X` and `defined(X)` are answered from the table, and a
     *       name left after expansion is 0, as the standard says; each such
     *       name is listed in `unknown`, so a caller can tell a condition
     *       that is false from one that only looks it.
     *
     * @param[in] _text  the condition.
     * @return the value, or why there is none.
     */
    D_NODISCARD
    DCResult condition(
        std::string_view _text
    ) const;

    /**
     * @brief Expands a text alone, every macro replaced, for display.
     *
     * @param[in] _text  the text.
     * @return the tokens spelled; the diagnostics dropped.
     */
    D_NODISCARD
    std::string expand(
        std::string_view _text
    ) const;

    /**
     * @brief Checks a definition without invoking it.
     *
     * @note Finds what any invocation would meet: a macro called in the
     *       body with the wrong number of arguments; a name in capitals that
     *       nothing defines, with what it might have meant; and, for an
     *       object-like macro, an operator at the top of the body, which
     *       binds to whatever surrounds the macro's use.
     *
     * @param[in] _macro  the definition, which need not be in the table.
     * @param[in] _scope  the names beyond the macros.
     * @return the diagnostics, warnings and notes.
     */
    D_NODISCARD
    std::vector<DCDiagnostic> lint(
        const DCMacro& _macro,
        const DCScope& _scope
    ) const;

private:
    DCSettings                     m_settings;
    std::map<std::string, DCMacro> m_macros;
    std::vector<std::string>       m_standard;
};

// 3.2    Directives
//------------------------------------------------------------------------------
// 3.2.1
// DCBranches
//   class: the conditionals a walk over a text is inside, and whether the
// branch it is in is taken. A condition that rests on a name nothing
// defines - one not reserved to the implementation, which would be a
// compiler's own - is taken as true, and a note says so: an environment
// is for evaluating, and the other headers a compiler would have read are
// not here.
class DCBranches
{
private:
    // DFrame
    //   struct: one conditional the walk is inside: whether the branch around
    // it is live (outer), whether the branch the walk is in is taken, and
    // whether a branch of it has been taken already (done), so a later #elif or
    // #else is not.
    struct DFrame
    {
        bool outer = true;
        bool taken = false;
        bool done  = false;
    };

public:
    /**
     * @brief Starts a walk outside every conditional.
     *
     * @param[in] _env  the environment conditions are evaluated in; it must
     *                  outlive the walk.
     */
    explicit
    DCBranches(
        const DCEnv& _env
    );

    /**
     * @brief Follows one directive, if it is a conditional.
     *
     * @param[in]  _line    the directive's tokens after the `#`: its name
     *                      first.
     * @param[in]  _number  its line, for notes.
     * @param[out] _notes   what was assumed, and what was ill-formed.
     * @return `true` if it was #if, #ifdef, #ifndef, #elif, #elifdef,
     *         #elifndef, #else or #endif.
     */
    bool feed(
        const std::vector<DCToken>& _line,
        int                         _number,
        std::vector<std::string>&   _notes
    );

    /**
     * @brief Says whether the walk is in a taken branch of every conditional it
     *        is inside.
     *
     * @return whether it is; true outside every conditional.
     */
    D_NODISCARD
    bool live() const;

    /**
     * @brief Says how many conditionals the walk is inside.
     *
     * @return how many are open.
     */
    D_NODISCARD
    std::size_t depth() const;

private:
    /**
     * @brief Decides whether a #if's or an #elif's condition holds.
     *
     * @param[in]     _line    the directive's tokens.
     * @param[in]     _number  its line.
     * @param[in,out] _notes   what was assumed goes here.
     * @return true or false; a condition resting on a name nothing defines is
     *         assumed true, and noted.
     */
    bool m_decide(
        const std::vector<DCToken>& _line,
        int                         _number,
        std::vector<std::string>&   _notes
    ) const;

    const DCEnv&        m_env;
    std::vector<DFrame> m_stack;
};

/**
 * @brief Finds a text's directive lines.
 *
 * @param[in] _tokens  the text's tokens.
 * @return for each `#` that starts a line, the line it is on and the tokens of
 *         the same directive after it.
 */
D_NODISCARD
std::vector<std::pair<int, std::vector<DCToken>>>
directive_lines(
    const std::vector<DCToken>& _tokens
);

/**
 * @brief Reads a #define's tokens, after the `#`, into a macro: its name, then
 *        - when a '(' follows the name with no space between - its parameters,
 *        then its body.
 *
 * @param[in]  _line   the directive's tokens.
 * @param[out] _macro  receives the macro.
 * @param[out] _body   receives where its body begins.
 * @param[out] _error  receives why, when it is no definition.
 * @return whether it was read.
 */
D_NODISCARD
bool
read_define(
    const std::vector<DCToken>& _line,
    DCMacro&                    _macro,
    std::size_t&                _body,
    std::string&                _error
);

/**
 * @brief Runs a text's directives into an environment.
 *
 * @note Reads #define and #undef, and the conditionals around them, the
 *       way a compiler would, but a condition that depends on a name
 *       nothing defines is taken as true and noted: the environment is
 *       for evaluating, and a compiler's other headers are not here. The
 *       rest of the text - declarations, code - is ignored.
 *
 * @param[in,out] _env    the environment.
 * @param[in]     _text   the text.
 * @param[out]    _notes  what was assumed or ignored, and what was wrong,
 *                        each with its line.
 * @return how many definitions were made.
 */
int
run_directives(
    DCEnv&                    _env,
    std::string_view          _text,
    std::vector<std::string>& _notes
);


//==============================================================================
// 4.  NAMES
//==============================================================================


// 4.1    Suggestions
//------------------------------------------------------------------------------
/**
 * @brief The names a misspelt one probably meant.
 *
 * @note Names are compared a word at a time, words being the runs between
 *       underscores: a word may be abbreviated (IDX for INDEX), mistyped by
 *       a letter, or missing or extra; a word replaced by another is a
 *       different name, not a misspelling of it.
 *
 * @param[in] _name        the name nothing defines.
 * @param[in] _candidates  the names that are defined.
 * @return the best one or two, or none.
 */
D_NODISCARD
std::vector<std::string>
suggest(
    const std::string&              _name,
    const std::vector<std::string>& _candidates
);

/**
 * @brief Writes a C type as written.
 *
 * @param[in] _type  the type.
 * @return the type's name, as the evaluation gave it.
 */
D_NODISCARD
std::string
type_text(
    const DCType& _type
);

/**
 * @brief The typed value of an integer literal written a given way.
 *
 * @param[in] _value     the bits; for a negative literal, its two's
 *                       complement.
 * @param[in] _negative  whether it is written as a negative number, (-3).
 * @param[in] _decimal   whether it is written in decimal, which C types
 *                       differently from the other bases.
 * @param[in] _suffix    its suffix.
 * @param[in] _settings  the language, level and data model.
 * @return the value, with the type C gives it.
 */
D_NODISCARD
DCValue
constant_value(
    DU64              _value,
    bool              _negative,
    bool              _decimal,
    DIntSuffix        _suffix,
    const DCSettings& _settings
);


}  // namespace bitwisedom


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

#endif  // DJINTERP_TOOLS_BITWISEDOM_CENV_HPP
