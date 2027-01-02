/*******************************************************************************
* djinterp [parse]                                                clang_util.hpp
*
* What the libclang front ends share: libclang's cursors read as djinterp's
* symbols, and the reading of a whole buffer.
*   The cx_ functions each read one thing of one cursor - its location, its
* name, its identity, its qualifiers, its text - as the symbol model holds it.
* clang_read does the rest of a front end's work: it has the compiler read the
* buffer, hands on its diagnostics, and records a symbol for each cursor that a
* DClangFrontEnd says is one. DCParser, DCppParser and DCppDefParser are three
* front ends made of it; a program can make its own.
*   All of it is the compiler's own reading, macros expanded and names resolved,
* and not the text's, but where a comment says so.
*
* HOW TO USE
* ----------
*   To read C or C++, use the front ends' headers, which name nothing of
* libclang's. Include this one to visit cursors of one's own, or to make a front
* end: describe it with a DClangFrontEnd and call clang_read.
*
* OPTIONS
* -------
*   clang_read takes the front ends' DClangOptions (clang_options.hpp).
*
* CONFIGURATION
* -------------
*   D_CFG_PARSE_LIBCLANG, set in modules/parse/config/c/cfg_parse.h: at 1, and
* where libclang's <clang-c/Index.h> is found, this header declares what its
* unit, src/djinterp/modules/parse/cpp/parsers/cpp/clang_util.cpp and the ones
* beside it, defines; otherwise it is empty. Compiles from C++17. A program
* that uses it links libclang, 14 or newer.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/parse/cpp/parsers/cpp/clang_util.hpp
* link(s):   https://clang.llvm.org/doxygen/group__CINDEX.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.03.18
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  A CURSOR'S FIELDS
    -----------------
    1.  Text
         1.  cx_to_string
         2.  cx_cursor_spelling
         3.  cx_type_spelling
         4.  cx_raw_comment
         5.  cx_signature
    2.  Place and identity
         1.  cx_source_location
         2.  cx_stable_id
         3.  cx_target_id
    3.  Properties
         1.  cx_access_specifier
         2.  cx_qualifiers
         3.  cx_is_definition
         4.  cx_has_no_body
         5.  cx_is_instance
    4.  Other cursors
         1.  cx_children
2.  KINDS
    -----
    1.  Which cursors are symbols
         1.  cx_symbol_kind_c
         2.  cx_symbol_kind_cpp
         3.  cx_symbol_kind_body
3.  A FRONT END
    -----------
    1.  Its description
         1.  cursor_kind_fn
         2.  cursor_enrich_fn
         3.  DClangFrontEnd
    2.  Reading
         1.  clang_read
*/

#ifndef DJINTERP_PARSE_PARSERS_CPP_CLANG_UTIL_HPP
#define DJINTERP_PARSE_PARSERS_CPP_CLANG_UTIL_HPP 1

// the floor, and whether the build reads through libclang
#include "../../../../../env/env.h"       // D_ENV_LANG_*
#include "../../../config/c/cfg_parse.h"  // D_INTERNAL_PARSE_LIBCLANG
#if ( D_ENV_LANG_IS_CPP17_OR_HIGHER &&                                        \
      (D_INTERNAL_PARSE_LIBCLANG == 1) )

// std
#include <string>  // std::string
#include <vector>  // std::vector
// clang
#include <clang-c/Index.h>  // CXCursor, CXString
// djinterp
#include "../../../../../cpp/djinterp.hpp"               // framework root
#include "../../../../../cpp/container/arena/arena.hpp"  // DNodeId
#include "../../parse.hpp"                               // DParseResult,
                                                         // DParseState
#include "../../symbol_model.hpp"                        // DSourceLocation,
                                                         // DSymbolData
#include "../../symbol_sink.hpp"                         // DSymbolSink
#include "./clang_options.hpp"                           // DClangOptions,
                                                         // DClangSpan
// re_std
#include "../../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t,
                                                             // uint16_t,
                                                             // uint64_t


NS_DJINTERP
NS_PARSE


//==============================================================================
// 1.  A CURSOR'S FIELDS
//==============================================================================

// 1.1    Text
//------------------------------------------------------------------------------
// 1.1.1
/**
 * @brief Takes a libclang string's text, and disposes of it.
 *
 * @param[in] _text  the string; not to be used after.
 * @return its text, or an empty one where it holds none.
 */
std::string
cx_to_string(
    CXString _text
);

// 1.1.2
/**
 * @brief A cursor's name.
 *
 * @param[in] _cursor  the cursor.
 * @return the name of what it declares, defines, calls or refers to,
 *         unqualified and without template arguments: a base's class, a using
 *         directive's namespace, a friend's own name, a call's function or the
 *         pointer it goes through; an #include's file, as it is written.
 *         A structured binding's variable, which has none, is named by its
 *         list, `[a, b]`. Empty where there is none, as for an unnamed struct,
 *         which libclang itself may name after its place.
 */
std::string
cx_cursor_spelling(
    CXCursor _cursor
);

// 1.1.3
/**
 * @brief A cursor's type, or what stands for one.
 *
 * @param[in] _cursor  the cursor.
 * @return its type as the compiler writes it: a record's or an enumeration's
 *         is its own name, qualified, with a template's parameters; a
 *         typedef's or an alias's, the type it names; an #include's, the path
 *         of the file it found; a namespace alias's, the namespace. Empty where
 *         there is none, or the compiler gives none, as of a variable template.
 */
std::string
cx_type_spelling(
    CXCursor _cursor
);

// 1.1.4
/**
 * @brief The comment that documents a cursor.
 *
 * @param[in] _cursor  the cursor.
 * @return the comment, its delimiters included; empty where there is none, and
 *         for a macro, whose comment the compiler does not keep. A
 *         documentation comment, unless the buffer was read with every comment
 *         kept (DClangOptions' m_all_comments).
 */
std::string
cx_raw_comment(
    CXCursor _cursor
);

// 1.1.5
/**
 * @brief The text of a cursor's declaration, on one line.
 *
 * @note A specialization of a variable template that a macro writes is without
 *       its head and its arguments, of which the compiler writes neither.
 *
 * @param[in] _cursor        the cursor.
 * @param[in] _initializers  whether a variable's or a member's has its
 *                           initializer.
 * @return the declaration as the compiler writes it, without a body or
 *         attributes: a function with its template head, specifiers,
 *         parameters and qualifiers; a record with its bases; an enumerator
 *         with its value; and as it is written in the file, its lines joined, a
 *         macro's definition or an #include. Empty where a cursor declares
 *         nothing.
 */
std::string
cx_signature(
    CXCursor _cursor,
    bool     _initializers
);

// 1.2    Place and identity
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Where a cursor stands.
 *
 * @note What a macro's expansion makes stands where the macro is used, but for
 *       a name given to the macro, which stands where it is written. A column
 *       past 65,535 reads as 65,535.
 *
 * @param[in] _cursor  the cursor.
 * @param[in] _span    what to cover.
 * @param[in] _sink    where the file's name is interned.
 * @return the file, and in it the span's line and column, from 1, its offset,
 *         from 0, and its length in bytes; 0 throughout where the cursor
 *         stands in no file.
 */
DSourceLocation
cx_source_location(
    CXCursor           _cursor,
    DClangSpan         _span,
    const DSymbolSink& _sink
);

// 1.2.2
/**
 * @brief The identity of what a cursor stands for, the same wherever it is
 *        read.
 *
 * @param[in] _cursor  the cursor.
 * @return a hash of libclang's name for the entity across translation units
 *         (its USR), so that a function's declarations and its definition have
 *         one identity; where it has no such name, as a statement, a hash of
 *         its file, its place there, its kind and its name.
 */
re_std::uint64_t
cx_stable_id(
    CXCursor _cursor
);

// 1.2.3
/**
 * @brief The identity of what a cursor refers to, as cx_stable_id gives it.
 *
 * @param[in] _cursor  the cursor.
 * @return the identity of a base's class, a using directive's or a namespace
 *         alias's namespace, what a using declaration or a friend names, a
 *         call's function, and what an expression names; for what the compiler
 *         made of a template unasked, the template's, or its member's. 0 for a
 *         cursor of another kind, and where it refers to nothing known, or to
 *         several, as a using declaration does to overloads.
 */
re_std::uint64_t
cx_target_id(
    CXCursor _cursor
);

// 1.3    Properties
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief A class member's or base's access.
 *
 * @param[in] _cursor  the cursor.
 * @return an access_specifier value; unspecified for what is neither.
 */
re_std::uint8_t
cx_access_specifier(
    CXCursor _cursor
);

// 1.3.2
/**
 * @brief The qualifiers of what a cursor declares.
 *
 * @note An inline variable's `inline` is read from the text before its name,
 *       so one that a macro writes, or that an earlier variable of the same
 *       declaration comes after, is not seen. An `explicit(...)` counts unless
 *       it is `explicit(false)`. A destructor's `noexcept`, and that of any
 *       function whose specification the language gives, counts only where its
 *       declaration says it.
 *
 * @param[in] _cursor  the cursor.
 * @param[in] _cpp17   whether the buffer was read as C++17 or later, from which
 *                     a function's type says whether its `noexcept(...)` holds;
 *                     before it, one counts unless it is `noexcept(false)`. One
 *                     that a template's arguments decide counts.
 * @return a set of qualifier's bits: the declaration's own specifiers; a
 *         member function's qualifiers after its parameters, and whether it is
 *         static or virtual by another declaration; and, of a variable, a
 *         member or a parameter, its type's.
 */
re_std::uint64_t
cx_qualifiers(
    CXCursor _cursor,
    bool     _cpp17
);

// 1.3.3
/**
 * @brief Whether a cursor defines what it declares.
 *
 * @param[in] _cursor  the cursor.
 * @return true for a function with a body, or defaulted or deleted, a record or
 *         an enumeration with its members, a variable with its storage, and a
 *         macro; and for what has no declaration apart from its definition, as
 *         a parameter. False for C's tentative definition, which another may
 *         replace.
 */
bool
cx_is_definition(
    CXCursor _cursor
);

// 1.3.4
/**
 * @brief Whether a cursor defines a function without a body of its own.
 *
 * @param[in] _cursor  the cursor.
 * @return true for a function that is `= default` or `= delete`. The compiler
 *         gives a defaulted one a body where something uses it, which no one
 *         wrote.
 */
bool
cx_has_no_body(
    CXCursor _cursor
);

// 1.3.5
/**
 * @brief Whether a cursor is what the compiler made of a template unasked.
 *
 * @param[in] _cursor  the cursor of a function, a variable or a static member.
 * @return true for an instance, which stands where its template or its
 *         template's member does; false for a specialization that is written
 *         out.
 */
bool
cx_is_instance(
    CXCursor _cursor
);

// 1.4    Other cursors
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief The cursors a cursor holds.
 *
 * @param[in] _cursor  the cursor.
 * @return them, in the compiler's order, those they hold in turn left out.
 */
std::vector<CXCursor>
cx_children(
    CXCursor _cursor
);


//==============================================================================
// 2.  KINDS
//==============================================================================

// 2.1    Which cursors are symbols
//------------------------------------------------------------------------------
// each gives a cursor's symbol kind, or symbol_kind::unknown for one that is no
// symbol of its reading
// 2.1.1
/**
 * @brief The symbol kind of a declaration, a macro or an #include in C.
 *
 * @param[in] _cursor  the cursor.
 * @return its kind, a union's its own; or unknown, as for a static assertion,
 *         which C's kinds have none for.
 */
re_std::uint16_t
cx_symbol_kind_c(
    CXCursor _cursor
);

// 2.1.2
/**
 * @brief The symbol kind of a declaration, a macro or an #include in C++.
 *
 * @param[in] _cursor  the cursor.
 * @return its kind: a template's is that of what it makes, from which its
 *         template qualifier tells it, and a union's is a struct's, as cpp.hpp
 *         has it; or unknown.
 */
re_std::uint16_t
cx_symbol_kind_cpp(
    CXCursor _cursor
);

// 2.1.3
/**
 * @brief The kind of what a function's body does.
 *
 * @param[in] _cursor  the cursor, in a body or a constructor's initializers.
 * @return a def_symbol_kind: a call, a local variable, a return statement, a
 *         reference to a member or to another declaration; or unknown.
 */
re_std::uint16_t
cx_symbol_kind_body(
    CXCursor _cursor
);


//==============================================================================
// 3.  A FRONT END
//==============================================================================

// 3.1    Its description
//------------------------------------------------------------------------------
// 3.1.1
// cursor_kind_fn
//   type: gives a cursor's symbol kind, or symbol_kind::unknown for one that a
// front end does not record, whose own declarations it is then asked about.
typedef re_std::uint16_t (*cursor_kind_fn)(CXCursor _cursor);

// 3.1.2
// cursor_enrich_fn
//   type: a front end's last look at a symbol before it is recorded, its fields
// filled; it may change any of them, and intern text through the sink. It may
// throw: what it throws comes out of clang_read.
typedef void (*cursor_enrich_fn)(CXCursor           _cursor,
                                 DSymbolData&       _data,
                                 const DSymbolSink& _sink,
                                 void*              _user);

// 3.1.3
// DClangFrontEnd
//   struct: what one front end brings to clang_read.
struct DClangFrontEnd
{
    const char*      m_language;     // what libclang's -x takes: "c", "c++"
    const char*      m_standard;     // the level where the options give none
    const char*      m_filename;     // the buffer's name where they give none
    cursor_kind_fn   m_kind;         // which cursors are symbols, and what kind
    cursor_enrich_fn m_enrich;       // a last look at each, or NULL
    void*            m_user;         // what m_enrich is handed
    bool             m_definitions;  // functions defined, and what their bodies
                                     // do (m_kind is asked there alone), in
                                     // place of declarations
};

// 3.2    Reading
//------------------------------------------------------------------------------
// 3.2.1
/**
 * @brief Reads the rest of a buffer as a translation unit, and records its
 *        symbols.
 *
 * @note A symbol goes under the symbol it stands in, in the compiler's order:
 *       a file's macros and includes, then its declarations. Each declaration
 *       is recorded once, where it is written; what the compiler makes unasked
 *       (an implicit member, a template's instance) is not, nor an explicit
 *       instantiation of a function or a variable, which libclang leaves out.
 *       A body's statements are looked through for what they declare; an
 *       expression is not. With m_definitions, a function's definition is
 *       recorded with its parameters and, in one list, all its body does,
 *       expressions looked through.
 *
 * @param[in,out] _state      the buffer; at its end after a parse that
 *                            succeeds, unmoved after one that fails. One that
 *                            begins past its start keeps its places: they count
 *                            from the whole buffer's.
 * @param[in]     _sink       where the symbols, their text and the diagnostics
 *                            go.
 * @param[in]     _options    what is asked for.
 * @param[in]     _front_end  the reading.
 * @return the translation unit's own node, the root of the rest; or an error:
 *         DParseStatusEndOfInput for an empty buffer, DParseStatusOverflow for
 *         one too large for the compiler, else a clang_status: the refusing
 *         diagnostic's severity, with its message, or unread, after which
 *         libclang keeps the copies it made of the buffer and the files.
 * @throws what the sink's string table or m_enrich throws; the symbols recorded
 *         before it are still in the context.
 */
DParseResult<DNodeId>
clang_read(
    DParseState<char>&    _state,
    const DSymbolSink&    _sink,
    const DClangOptions&  _options,
    const DClangFrontEnd& _front_end
);

NS_END  // parse
NS_END  // djinterp

#endif  // the floor, and D_INTERNAL_PARSE_LIBCLANG


#endif  // DJINTERP_PARSE_PARSERS_CPP_CLANG_UTIL_HPP
