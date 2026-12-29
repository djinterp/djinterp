/*******************************************************************************
* djinterp [parse]                                                clang_util.cpp
*
*   libclang's cursors read as djinterp's symbols, declared in clang_util.hpp.
*   Most of a cursor's fields are a call of libclang's. What it has no call for
* is read from a declaration as the compiler prints it, which is one spelling
* whatever the file's was, with macros expanded and comments gone: a function's
* specifiers and the qualifiers after its parameters, a friend's name, a
* conversion template's. What the compiler leaves out of that is read from the
* file itself: a macro's definition, an #include and a `using enum`; the head
* and the arguments of a variable template's specialization; the words `inline`,
* of a variable, and `noexcept`, where the language may have given it; and a
* name's extent, of which libclang gives the start alone.
*   The reading of a whole buffer is clang_reader.cpp's.
*
*
* requires:  C++17 <--> C++26
* path:      /src/djinterp/modules/parse/cpp/parsers/cpp/clang_util.cpp
* link(s):   https://clang.llvm.org/doxygen/group__CINDEX.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.03.18
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../../../inc/djinterp/modules/parse/cpp/parsers/cpp/clang_util.hpp"  // corresponding header

#if ( D_ENV_LANG_IS_CPP17_OR_HIGHER &&                                        \
      (D_INTERNAL_PARSE_LIBCLANG == 1) )

// std
#include <algorithm>  // std::max, std::min
#include <cstddef>    // std::size_t
#include <exception>  // std::current_exception, std::exception_ptr,
                      // std::rethrow_exception
#include <iterator>   // std::size
#include <string>     // std::string, std::to_string
#include <vector>     // std::vector
// djinterp
#include "../../../../../../../inc/djinterp/c/util/dhash.h"  // d_hash_fnv1a64_bytes
#include "../../../../../../../inc/djinterp/modules/parse/cpp/parsers/c/c.hpp"  // symbol_kind::union_decl


NS_DJINTERP
NS_PARSE


//==============================================================================
// 1.  TEXT
//==============================================================================

/**
 * @brief Whether a character may stand in a name.
 *
 * @param[in] _c  the character.
 * @return true for a letter, a digit, `_`, `$` and any byte past ASCII, which
 *         is part of a letter written in UTF-8.
 */
static
bool
cx_is_name_character(
    char _c
)
{
    return ( ( (_c >= 'a') && (_c <= 'z') )  ||
             ( (_c >= 'A') && (_c <= 'Z') )  ||
             ( (_c >= '0') && (_c <= '9') )  ||
             (_c == '_')                     ||
             (_c == '$')                     ||
             (static_cast<unsigned char>(_c) >= 0x80u) );
}

/**
 * @brief Whether a character is white space.
 *
 * @param[in] _c  the character.
 * @return true for a space, a tab, a line's end and the rest of C's six.
 */
static
bool
cx_is_space(
    char _c
)
{
    return ( (_c == ' ') ||
             ( (_c >= '\t') && (_c <= '\r') ) );
}

/**
 * @brief Whether a text begins with another.
 *
 * @param[in] _text  the text.
 * @param[in] _lead  what it may begin with.
 * @return true when it does.
 */
static
bool
cx_begins_with(
    const std::string& _text,
    const std::string& _lead
)
{
    return (_text.compare(0u, _lead.size(), _lead) == 0);
}

/**
 * @brief Whether a text ends with another.
 *
 * @param[in] _text  the text.
 * @param[in] _tail  what it may end with.
 * @return true when it does.
 */
static
bool
cx_ends_with(
    const std::string& _text,
    const std::string& _tail
)
{
    return ( (_text.size() >= _tail.size()) &&
             (_text.compare(_text.size() - _tail.size(),
                            _tail.size(),
                            _tail) == 0) );
}

/**
 * @brief Steps over a string or a character in quotes.
 *
 * @param[in] _text  the text.
 * @param[in] _at    where the opening quote stands.
 * @return the position after the closing quote; or the line's end, or the
 *         text's, where there is none.
 */
static
std::size_t
cx_past_quotes(
    const std::string& _text,
    std::size_t        _at
)
{
    const char  quote = _text[_at];
    std::size_t at    = _at + 1u;

    // a backslash takes the character after it along
    while ( (at < _text.size())   &&
            (_text[at] != quote)  &&
            (_text[at] != '\n') )
    {
        at += (_text[at] == '\\') ? 2u : 1u;
    }

    // the closing quote itself, and not the line's end
    if ( (at < _text.size()) &&
         (_text[at] == quote) )
    {
        ++at;
    }

    return (std::min)(at,
                      _text.size());
}

/**
 * @brief Steps over what a bracket opens.
 *
 * @param[in] _text  the text.
 * @param[in] _at    where the opening bracket stands: ( [ { or <.
 * @return the position after the bracket that closes it, or the text's end
 *         where none does.
 *
 * The four kinds nest, and what stands in quotes is no bracket. An angle
 * bracket is one only outside the other three, where it cannot be an operator,
 * and the end of an arrow is none.
 */
static
std::size_t
cx_past_brackets(
    const std::string& _text,
    std::size_t        _at
)
{
    std::string closers;
    std::size_t at = _at;

    // closers holds what closes each bracket still open, the innermost last
    do
    {
        const char c     = _text[at];
        const bool angle = ( (closers.empty()) ||
                             (closers.back() == '>') );

        // a string's or a character's own brackets are text
        if ( (c == '"') ||
             (c == '\'') )
        {
            at = cx_past_quotes(_text,
                                at);

            continue;
        }

        // another one opened, or the innermost closed
        if (c == '(')
        {
            closers += ')';
        }
        else if (c == '[')
        {
            closers += ']';
        }
        else if (c == '{')
        {
            closers += '}';
        }
        else if ( (c == '<') &&
                  (angle) )
        {
            closers += '>';
        }
        else if ( (!closers.empty())     &&
                  (c == closers.back())  &&
                  ( (c != '>') ||
                    (_text[at - 1u] != '-') ) )
        {
            closers.pop_back();
        }

        ++at;
    }
    while ( (at < _text.size()) &&
            (!closers.empty()) );

    return at;
}

/**
 * @brief Steps over a name, as a file may write it.
 *
 * @param[in] _text  the text.
 * @param[in] _at    where the name may begin.
 * @param[in] _name  the name, as the compiler writes it.
 * @return the position after the name; `_at` itself where something else
 *         stands there, or a longer name.
 *
 * A file may put space in an operator's name where the compiler has none, and
 * leave out what it has, so space is passed over in both; but not where it
 * would join two words into one.
 */
static
std::size_t
cx_past_name(
    const std::string& _text,
    std::size_t        _at,
    const std::string& _name
)
{
    std::size_t at   = _at;
    char        last = ' ';

    // each character of the name that is not space
    for (const char next : _name)
    {
        // space in the name parts words
        if (cx_is_space(next))
        {
            last = ' ';

            continue;
        }

        // space in the text does no harm but inside a word
        while ( (at > _at)                &&
                (at < _text.size())       &&
                (cx_is_space(_text[at]))  &&
                ( (!cx_is_name_character(last)) ||
                  (!cx_is_name_character(next)) ) )
        {
            ++at;
        }

        // something else
        if ( (at >= _text.size()) ||
             (_text[at] != next) )
        {
            return _at;
        }

        last = next;
        ++at;
    }

    // a longer name begins with this one
    return ( (at < _text.size())           &&
             (cx_is_name_character(last))  &&
             (cx_is_name_character(_text[at])) )
        ? _at
        : at;
}

/**
 * @brief Whether a text has a word, by itself and outside quotes.
 *
 * @param[in] _text  the text.
 * @param[in] _word  the word.
 * @return true when it has.
 */
static
bool
cx_has_word(
    const std::string& _text,
    const std::string& _word
)
{
    std::size_t at = 0u;

    // word by word, over whatever stands between
    while (at < _text.size())
    {
        std::size_t end = at;

        // a string's or a character's words are its own
        if ( (_text[at] == '"') ||
             (_text[at] == '\'') )
        {
            at = cx_past_quotes(_text,
                                at);

            continue;
        }

        // the word that begins here, if one does
        while ( (end < _text.size()) &&
                (cx_is_name_character(_text[end])) )
        {
            ++end;
        }

        // the one looked for
        if ( (end > at) &&
             (_text.compare(at, end - at, _word) == 0) )
        {
            return true;
        }

        at = (std::max)(end,
                        at + 1u);
    }

    return false;
}

/**
 * @brief Puts a text on one line.
 *
 * @param[in] _text  the text.
 * @return it with each run of white space outside quotes one space, none at
 *         either end, and each line that a backslash continues joined to the
 *         next.
 */
static
std::string
cx_one_line(
    const std::string& _text
)
{
    std::string joined;
    std::string line;
    std::size_t at  = 0u;
    bool        gap = false;

    // a backslash at a line's end takes the line's end with it, even in a word
    while (at < _text.size())
    {
        // the pair, or a character
        if (_text.compare(at, 2u, "\\\n") == 0)
        {
            at += 2u;
        }
        else if (_text.compare(at, 3u, "\\\r\n") == 0)
        {
            at += 3u;
        }
        else
        {
            joined += _text[at];
            ++at;
        }
    }

    at = 0u;

    // then the white space, which stays as it is in quotes
    while (at < joined.size())
    {
        std::size_t end = at + 1u;

        // counted once, and written before what follows it
        if (cx_is_space(joined[at]))
        {
            gap = true;
            at  = end;

            continue;
        }

        // a string or a character goes over whole
        if ( (joined[at] == '"') ||
             (joined[at] == '\'') )
        {
            end = cx_past_quotes(joined,
                                 at);
        }

        // never at the front
        if ( (gap) &&
             (!line.empty()) )
        {
            line += ' ';
        }

        line.append(joined,
                    at,
                    end - at);
        gap = false;
        at  = end;
    }

    return line;
}

/*
cx_to_string
  The string is held by a guard while its text is copied, so that it is disposed
of even where the copy runs out of memory.
*/
std::string
cx_to_string(
    CXString _text
)
{
    // DHeldText
    //   struct: a libclang string, disposed of with its scope.
    struct DHeldText
    {
        CXString m_text;

        /**
         * @brief Disposes of the string.
         */
        ~DHeldText()
        {
            clang_disposeString(m_text);
        }
    };

    const DHeldText   held = { _text };
    const char* const text = clang_getCString(held.m_text);

    return (text != nullptr) ? std::string(text) : std::string();
}

/**
 * @brief Prints a declaration as the compiler writes it, on one line.
 *
 * @param[in] _cursor        the declaration.
 * @param[in] _attributes    whether to print its attributes, among which the
 *                           compiler counts override, final and constinit.
 * @param[in] _initializers  whether to print a variable's initializer.
 * @return the text, without a function's body, and with a record's as `{}`;
 *         empty for what is no declaration.
 */
static
std::string
cx_print(
    CXCursor _cursor,
    bool     _attributes,
    bool     _initializers
)
{
    const CXPrintingPolicy policy =
        clang_getCursorPrintingPolicy(_cursor);

    clang_PrintingPolicy_setProperty(policy,
                                     CXPrintingPolicy_TerseOutput,
                                     1u);
    clang_PrintingPolicy_setProperty(policy,
                                     CXPrintingPolicy_PolishForDeclaration,
                                     (_attributes) ? 0u : 1u);
    clang_PrintingPolicy_setProperty(policy,
                                     CXPrintingPolicy_SuppressInitializers,
                                     (_initializers) ? 0u : 1u);

    const CXString text = clang_getCursorPrettyPrinted(_cursor,
                                                       policy);

    clang_PrintingPolicy_dispose(policy);

    return cx_one_line(cx_to_string(text));
}


//==============================================================================
// 2.  PLACES
//==============================================================================

// DPlace
//   struct: a file, and a place in it.
struct DPlace
{
    CXFile   m_file;
    unsigned m_line;
    unsigned m_column;
    unsigned m_offset;
};

/**
 * @brief Reads a location.
 *
 * @param[in] _location  the location.
 * @return its place: of what a macro makes, where the macro is used, or where
 *         the argument it came from is written. A null file where it has none.
 */
static
DPlace
cx_place(
    CXSourceLocation _location
)
{
    DPlace place = { nullptr, 0u, 0u, 0u };

    clang_getFileLocation(_location,
                          &place.m_file,
                          &place.m_line,
                          &place.m_column,
                          &place.m_offset);

    return place;
}

/**
 * @brief How much of a file stands between two places.
 *
 * @param[in] _begin  the first.
 * @param[in] _end    the second.
 * @return the length in bytes; 0 where the two are not of one file in this
 *         order, as for a declaration that one file begins and another ends.
 *
 * Two files are compared by their handles, of which a file has one: to
 * clang_File_isEqual, any two files held in memory are the same.
 */
static
unsigned
cx_length(
    const DPlace& _begin,
    const DPlace& _end
)
{
    return ( (_begin.m_file != nullptr)      &&
             (_begin.m_file == _end.m_file)  &&
             (_end.m_offset > _begin.m_offset) )
        ? (_end.m_offset - _begin.m_offset)
        : 0u;
}

/**
 * @brief The text of a file from a place on.
 *
 * @param[in] _cursor  a cursor of the translation unit that read the file.
 * @param[in] _begin   the place.
 * @param[in] _length  how much of it.
 * @return the text; empty where the file has none.
 */
static
std::string
cx_file_text(
    CXCursor      _cursor,
    const DPlace& _begin,
    unsigned      _length
)
{
    std::size_t       size = 0u;
    const char* const text = (_begin.m_file != nullptr)
        ? clang_getFileContents(clang_Cursor_getTranslationUnit(_cursor),
                                _begin.m_file,
                                &size)
        : nullptr;

    return ( (text != nullptr)          &&
             (_begin.m_offset <= size)  &&
             (_length <= (size - _begin.m_offset)) )
        ? std::string(text + _begin.m_offset,
                      _length)
        : std::string();
}

/**
 * @brief The text of a cursor's extent, as it is written, on one line.
 *
 * @param[in] _cursor  the cursor.
 * @return the text.
 */
static
std::string
cx_extent_text(
    CXCursor _cursor
)
{
    const CXSourceRange extent = clang_getCursorExtent(_cursor);
    const DPlace        begin  = cx_place(clang_getRangeStart(extent));
    const DPlace        end    = cx_place(clang_getRangeEnd(extent));

    return cx_one_line(cx_file_text(_cursor,
                                    begin,
                                    cx_length(begin,
                                              end)));
}


//==============================================================================
// 3.  OTHER CURSORS
//==============================================================================

// DChildren
//   struct: what cx_children's visit fills: the children, and what a visit
// threw, which must not pass through libclang's frames, which are C's.
struct DChildren
{
    std::vector<CXCursor> m_cursors;
    std::exception_ptr    m_thrown;
};

/**
 * @brief Keeps a child: the visit cx_children has libclang make.
 *
 * @param[in]     _child     the child.
 * @param[in]     _parent    the cursor it is a child of, which is known.
 * @param[in,out] _children  the DChildren it is put in.
 * @return to go on with the next; to stop where memory ran out.
 */
static
CXChildVisitResult
cx_keep_child(
    CXCursor     _child,
    CXCursor     _parent,
    CXClientData _children
)
{
    DChildren* const children = static_cast<DChildren*>(_children);

    (void)_parent;

    // what the vector throws waits for cx_children
    D_TRY
    {
        children->m_cursors.push_back(_child);
    }
    D_CATCH_ALL
    {
        children->m_thrown = std::current_exception();

        return CXChildVisit_Break;
    }

    return CXChildVisit_Continue;
}

/*
cx_children
  One call of libclang's for one level, so that a reading keeps its own stack
and an expression's depth is no concern of the machine's.
*/
std::vector<CXCursor>
cx_children(
    CXCursor _cursor
)
{
    DChildren children;

    clang_visitChildren(_cursor,
                        &cx_keep_child,
                        &children);

    // thrown here, among C++ frames
    if (children.m_thrown)
    {
        std::rethrow_exception(children.m_thrown);
    }

    return std::move(children.m_cursors);
}


//==============================================================================
// 4.  WHAT A CURSOR IS
//==============================================================================

// CX_CONCEPT_KIND
//   constant: a concept's cursor kind, which clang-c names from LLVM 15 on.
// LLVM 14 gives a concept as a declaration that is not exposed.
static D_CONSTEXPR_VAR int CX_CONCEPT_KIND = 604;

// CX_TEMPLATE_HEAD
//   constant: what the text of a template begins with, but for that of a
// specialization written out, whose head is empty.
static const char CX_TEMPLATE_HEAD[] = "template <";

/**
 * @brief Whether a cursor's kind is a function's: free or a member, or a
 *        template of either.
 *
 * @param[in] _kind  the kind.
 * @return true when it is.
 */
static
bool
cx_is_function(
    int _kind
)
{
    return ( (_kind == CXCursor_FunctionDecl)        ||
             (_kind == CXCursor_CXXMethod)           ||
             (_kind == CXCursor_Constructor)         ||
             (_kind == CXCursor_Destructor)          ||
             (_kind == CXCursor_ConversionFunction)  ||
             (_kind == CXCursor_FunctionTemplate) );
}

/**
 * @brief Whether a cursor's kind is a record's: a struct's, a class's or a
 *        union's, or a template's of one.
 *
 * @param[in] _kind  the kind.
 * @return true when it is.
 */
static
bool
cx_is_record(
    int _kind
)
{
    return ( (_kind == CXCursor_StructDecl)     ||
             (_kind == CXCursor_ClassDecl)      ||
             (_kind == CXCursor_UnionDecl)      ||
             (_kind == CXCursor_ClassTemplate)  ||
             (_kind == CXCursor_ClassTemplatePartialSpecialization) );
}

/**
 * @brief The kind a template's cursor would have were it no template.
 *
 * @param[in] _cursor  the cursor.
 * @return a record template's or a function template's own kind, as a class's
 *         or a constructor's; any other cursor's kind as it is.
 */
static
CXCursorKind
cx_plain_kind(
    CXCursor _cursor
)
{
    const CXCursorKind kind = clang_getCursorKind(_cursor);

    return ( (kind == CXCursor_ClassTemplate)                       ||
             (kind == CXCursor_ClassTemplatePartialSpecialization)  ||
             (kind == CXCursor_FunctionTemplate) )
        ? clang_getTemplateCursorKind(_cursor)
        : kind;
}

/**
 * @brief The kind of a declaration that libclang has none for.
 *
 * @param[in] _cursor  a cursor of the kind CXCursor_UnexposedDecl.
 * @return CXCursor_VarDecl for a variable template or a specialization of one,
 *         for a structured binding's variable and for each name it binds;
 *         CXCursor_FunctionDecl for a deduction guide; CX_CONCEPT_KIND for LLVM
 *         14's concept; CXCursor_UnexposedDecl for the rest, as a linkage
 *         block.
 */
static
int
cx_unexposed_kind(
    CXCursor _cursor
)
{
    const std::string name = cx_to_string(clang_getCursorSpelling(_cursor));

    // no name: a linkage block, whose text is all that is in it, an assembly
    // statement, a lone semicolon
    if (name.empty())
    {
        return CXCursor_UnexposedDecl;
    }

    // a deduction guide, which the compiler names for its class
    if (cx_begins_with(name,
                       "<deduction guide"))
    {
        return CXCursor_FunctionDecl;
    }

    const std::string text = cx_print(_cursor,
                                      false,
                                      false);

    // a template, of a variable or a concept: neither has a type
    if (cx_begins_with(text,
                       CX_TEMPLATE_HEAD))
    {
        const std::size_t head = cx_past_brackets(text,
                                                  text.find('<'));

        return (text.compare(head, 9u, " concept ") == 0)
            ? CX_CONCEPT_KIND
            : static_cast<int>(CXCursor_VarDecl);
    }

    return (clang_getCursorType(_cursor).kind != CXType_Invalid)
        ? CXCursor_VarDecl
        : CXCursor_UnexposedDecl;
}

/**
 * @brief A cursor's kind, the declarations that libclang has none for told
 *        apart.
 *
 * @param[in] _cursor  the cursor.
 * @return its kind; an int, since clang-c names not all of them before LLVM 15.
 */
static
int
cx_kind(
    CXCursor _cursor
)
{
    const CXCursorKind kind = clang_getCursorKind(_cursor);

    return (kind == CXCursor_UnexposedDecl) ? cx_unexposed_kind(_cursor)
                                            : static_cast<int>(kind);
}

/**
 * @brief Whether a cursor is a partial specialization of a variable template.
 *
 * @param[in] _cursor  the cursor.
 * @return true when it is, which libclang's name for it across translation
 *         units says; its text, but for the type, could be an instance's.
 */
static
bool
cx_is_partial_variable(
    CXCursor _cursor
)
{
    return ( (clang_getCursorKind(_cursor) == CXCursor_UnexposedDecl) &&
             (cx_to_string(clang_getCursorUSR(_cursor)).find("@VP>") !=
              std::string::npos) );
}

/**
 * @brief Whether a cursor is a template.
 *
 * @param[in] _cursor  the cursor.
 * @return true for a template of a record, a function, an alias or a variable,
 *         a partial specialization, and a concept.
 */
static
bool
cx_is_template(
    CXCursor _cursor
)
{
    const CXCursorKind kind = clang_getCursorKind(_cursor);

    // a variable's, a deduction guide's and LLVM 14's concept show it in their
    // text; but not a linkage block, whose text is all that is in it
    if (kind == CXCursor_UnexposedDecl)
    {
        return ( (cx_unexposed_kind(_cursor) != CXCursor_UnexposedDecl) &&
                 ( (cx_is_partial_variable(_cursor)) ||
                   (cx_begins_with(cx_print(_cursor,
                                            false,
                                            false),
                                   CX_TEMPLATE_HEAD)) ) );
    }

    return ( (kind == CXCursor_ClassTemplate)                       ||
             (kind == CXCursor_ClassTemplatePartialSpecialization)  ||
             (kind == CXCursor_FunctionTemplate)                    ||
             (kind == CXCursor_TypeAliasTemplateDecl)               ||
             (static_cast<int>(kind) == CX_CONCEPT_KIND) );
}

/**
 * @brief Whether a cursor is a `using enum` declaration, which libclang gives
 *        the kind of the enumeration it names.
 *
 * @param[in] _cursor  the cursor.
 * @return true when it is: of the two, it is the one without a type.
 */
static
bool
cx_is_using_enum(
    CXCursor _cursor
)
{
    return ( (clang_getCursorKind(_cursor) == CXCursor_EnumDecl) &&
             (clang_getCursorType(_cursor).kind == CXType_Invalid) );
}

static
CXCursor
cx_written(
    CXCursor _cursor
);

/**
 * @brief The cursors of the scope around a variable, as that is written.
 *
 * @param[in] _cursor  the variable's cursor.
 * @return them, in the compiler's order; those of a class template, for the
 *         member of its instance, whose own libclang does not give.
 */
static
std::vector<CXCursor>
cx_around(
    CXCursor _cursor
)
{
    return cx_children(cx_written(clang_getCursorSemanticParent(_cursor)));
}

/**
 * @brief Whether a cursor is an instance of a variable template, which libclang
 *        gives as it gives a specialization of one.
 *
 * @param[in] _cursor  the cursor.
 * @return true when it is, an explicit one too.
 *
 * An instance covers its template's text, whose head has parameters; an
 * explicit one's own begins with `template` alone; and a full specialization's
 * head is empty. Where the text has no head, as when a macro writes it, the
 * places tell: an instance stands where its template does, and a specialization
 * by itself.
 */
static
bool
cx_is_variable_instance(
    CXCursor _cursor
)
{
    // a template has no type, and a name that a binding binds no text
    if ( (clang_getCursorKind(_cursor) != CXCursor_UnexposedDecl)  ||
         (cx_unexposed_kind(_cursor) != CXCursor_VarDecl)          ||
         (clang_getCursorType(_cursor).kind == CXType_Invalid)     ||
         (cx_print(_cursor, false, false).empty())                 ||
         (cx_begins_with(cx_to_string(clang_getCursorSpelling(_cursor)),
                         "["))                                     ||
         (cx_is_partial_variable(_cursor)) )
    {
        return false;
    }

    const std::string text = cx_extent_text(_cursor);

    // the head, in the file
    if (cx_past_name(text, 0u, "template") > 0u)
    {
        return (cx_past_name(text, 0u, "template<>") == 0u);
    }

    // in the scope that holds both
    for (const CXCursor child : cx_around(_cursor))
    {
        // another at the same place
        if ( (clang_equalCursors(child, _cursor) == 0u) &&
             (clang_equalLocations(clang_getCursorLocation(child),
                                   clang_getCursorLocation(_cursor)) != 0u) )
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief The template that an instance of a variable template is of, which
 *        libclang does not say.
 *
 * @param[in] _cursor  the instance's cursor.
 * @return the template, or the partial specialization, that stands where the
 *         instance does; for an explicit instance that stands by itself, the
 *         template of its name; the instance itself where there is neither.
 */
static
CXCursor
cx_variable_template(
    CXCursor _cursor
)
{
    const std::string name  = cx_to_string(clang_getCursorSpelling(_cursor));
    CXCursor          found = _cursor;

    // in the scope that holds both
    for (const CXCursor child : cx_around(_cursor))
    {
        // a template of the name, or a partial specialization of one
        if ( (clang_getCursorKind(child) != CXCursor_UnexposedDecl)  ||
             (cx_to_string(clang_getCursorSpelling(child)) != name)  ||
             (!cx_is_template(child)) )
        {
            continue;
        }

        // the very one; or, until it is found, the first
        if (clang_equalLocations(clang_getCursorLocation(child),
                                 clang_getCursorLocation(_cursor)) != 0u)
        {
            return child;
        }
        else if (clang_equalCursors(found, _cursor) != 0u)
        {
            found = child;
        }
    }

    return found;
}

/**
 * @brief The declaration, as it is written, that a cursor's comes from.
 *
 * @param[in] _cursor  a declaration's cursor.
 * @return for what the compiler makes of a template or of its member, the
 *         template or the member; the cursor itself for any other, a
 *         specialization that is written out among them.
 *
 * What is made of a template stands where the template does, which is how it is
 * told from a specialization.
 */
static
CXCursor
cx_written(
    CXCursor _cursor
)
{
    const CXCursor source = clang_getSpecializedCursorTemplate(_cursor);

    // which libclang has nothing for
    if (cx_is_variable_instance(_cursor))
    {
        return cx_variable_template(_cursor);
    }

    // no template's, or a specialization of its own
    if ( (clang_Cursor_isNull(source)) ||
         (!clang_equalLocations(clang_getCursorLocation(_cursor),
                                clang_getCursorLocation(source))) )
    {
        return _cursor;
    }

    return cx_written(source);
}

/*
cx_is_instance
  A class template's instance is no child of anything; what is left is a static
member's, a member function's and a variable's.
*/
bool
cx_is_instance(
    CXCursor _cursor
)
{
    return ( (cx_is_variable_instance(_cursor)) ||
             (clang_equalCursors(cx_written(_cursor),
                                 _cursor) == 0u) );
}

/*
cx_has_no_body
  Both are definitions, though libclang calls a defaulted function one only once
something has used it, when the compiler has made it a body.
*/
bool
cx_has_no_body(
    CXCursor _cursor
)
{
    const std::string text = (cx_is_function(cx_kind(_cursor)))
        ? cx_print(_cursor,
                   false,
                   false)
        : std::string();

    return ( (cx_ends_with(text, " = default")) ||
             (cx_ends_with(text, " = delete")) );
}

// DTokens
//   struct: the tokens of a stretch of a file, disposed of with its scope.
struct DTokens
{
    CXTranslationUnit m_unit;
    CXToken*          m_tokens;
    unsigned          m_count;

    /**
     * @brief Reads the tokens between two places of a file.
     *
     * @param[in] _cursor  a cursor of the translation unit the file is in.
     * @param[in] _begin   where the first token begins.
     * @param[in] _end     where the last one ends.
     */
    DTokens(
        CXCursor         _cursor,
        CXSourceLocation _begin,
        CXSourceLocation _end
    )
        : m_unit(clang_Cursor_getTranslationUnit(_cursor)),
          m_tokens(nullptr),
          m_count(0u)
    {
        clang_tokenize(m_unit,
                       clang_getRange(_begin,
                                      _end),
                       &m_tokens,
                       &m_count);
    }

    /**
     * @brief Disposes of the tokens.
     */
    ~DTokens()
    {
        clang_disposeTokens(m_unit,
                            m_tokens,
                            m_count);
    }

    // the tokens have one owner, which disposes of them
    DTokens(
        const DTokens& _other
    ) = delete;

    DTokens& operator=(
        const DTokens& _other
    ) = delete;

    // text
    //   method: a token's spelling; empty past the last.
    std::string text(
        unsigned _at
    ) const
    {
        return (_at < m_count)
            ? cx_to_string(clang_getTokenSpelling(m_unit,
                                                  m_tokens[_at]))
            : std::string();
    }

    // past
    //   method: the token after a bracket's own closing one.
    unsigned past(
        unsigned    _at,
        const char* _open,
        const char* _close
    ) const
    {
        unsigned depth = 0u;
        unsigned at    = _at;

        // to the end, where it is not closed
        while (at < m_count)
        {
            const std::string token = text(at);

            ++at;
            depth += (token == _open)  ? 1u : 0u;
            depth -= (token == _close) ? 1u : 0u;

            // closed
            if (depth == 0u)
            {
                break;
            }
        }

        return at;
    }
};

/**
 * @brief Whether a function's exception specification is the language's doing,
 *        and not its declaration's.
 *
 * @param[in] _cursor  the function's cursor.
 * @return true for a destructor, a deallocation function and one that is
 *         defaulted or deleted, after whose parameters no specification is
 *         written, nor a macro that may be one.
 *
 * The compiler works these specifications out only once something depends on
 * them, so what it says of a function would change with the code around it.
 */
static
bool
cx_is_noexcept_implied(
    CXCursor _cursor
)
{
    const CXSourceLocation name = clang_getCursorLocation(_cursor);
    const CXSourceLocation last =
        clang_getRangeEnd(clang_getCursorExtent(_cursor));

    // the three that have one unwritten, where the file itself shows it
    if ( ( (cx_plain_kind(_cursor) != CXCursor_Destructor)  &&
           (!cx_begins_with(cx_to_string(clang_getCursorSpelling(_cursor)),
                            "operator delete"))             &&
           (!cx_has_no_body(_cursor)) )                    ||
         (cx_length(cx_place(name), cx_place(last)) == 0u) )
    {
        return false;
    }

    const DTokens tokens(_cursor,
                         name,
                         last);
    unsigned      at = 0u;

    // to its parameters, and past them
    while ( (at < tokens.m_count) &&
            (tokens.text(at) != "(") )
    {
        ++at;
    }

    at = tokens.past(at,
                     "(",
                     ")");

    // up to its body, or what stands for one
    while (at < tokens.m_count)
    {
        const std::string token = tokens.text(at);

        // written, or perhaps by a macro; or the end of what may be
        if ( (token == "noexcept")  ||
             (token == "throw")     ||
             ( (clang_getTokenKind(tokens.m_tokens[at]) ==
                    CXToken_Identifier)  &&
               (token != "override")     &&
               (token != "final") ) )
        {
            return false;
        }
        else if ( (token == "{")  ||
                  (token == "=")  ||
                  (token == ":") )
        {
            break;
        }

        // an attribute's own names are none of these
        at = (token == "[") ? tokens.past(at, "[", "]")
           : (token == "(") ? tokens.past(at, "(", ")")
                            : (at + 1u);
    }

    return true;
}

/**
 * @brief Takes the exception specification out of a function's text, or its
 *        type's.
 *
 * @param[in] _text  the text.
 * @return it without the `noexcept`, and its condition, that follows its
 *         parameters.
 */
static
std::string
cx_without_noexcept(
    const std::string& _text
)
{
    const std::string word   = " noexcept";
    std::size_t       at     = 0u;
    bool              passed = false;

    // over whole brackets, the first of which holds the parameters
    while (at < _text.size())
    {
        // the word, and its condition
        if ( (passed) &&
             (_text.compare(at, word.size(), word) == 0) )
        {
            const std::size_t end = at + word.size();
            const std::size_t all = ( (end < _text.size()) &&
                                      (_text[end] == '(') )
                ? cx_past_brackets(_text,
                                   end)
                : end;

            return _text.substr(0u, at) + _text.substr(all);
        }

        passed = ( (passed) ||
                   (_text[at] == '(') );
        at     = ( (_text[at] == '(')  ||
                   (_text[at] == '[')  ||
                   ( (_text[at] == '<')  &&
                     (at > 0u)           &&
                     (cx_is_name_character(_text[at - 1u])) ) )
            ? cx_past_brackets(_text,
                               at)
            : (at + 1u);
    }

    return _text;
}

/**
 * @brief The text of an explicit instantiation of a class template.
 *
 * @param[in] _cursor  the cursor of a record.
 * @return its text, as `extern template struct S<int>`; empty for any other
 *         record, a specialization among them, which libclang prints the same.
 *
 * A specialization is told by its own head, `template<>`, or, where a macro
 * writes that, by its body.
 */
static
std::string
cx_instantiation_text(
    CXCursor _cursor
)
{
    const std::string head = "template<> ";
    std::string       text = cx_print(_cursor,
                                      false,
                                      false);

    // neither of the two
    if (!cx_begins_with(text,
                        head))
    {
        return std::string();
    }

    const std::string written = cx_extent_text(_cursor);

    // a specialization, declared or defined
    if ( (cx_begins_with(written, "template<"))   ||
         (cx_begins_with(written, "template <"))  ||
         ( (!written.empty()) &&
           (written.back() == '}') ) )
    {
        return std::string();
    }

    text.replace(0u,
                 head.size(),
                 (cx_begins_with(written, "extern")) ? "extern template "
                                                     : "template ");

    return text;
}

/*
cx_is_definition
  libclang calls a macro no definition, nor a deleted function; and a deduction
guide, and an explicit instantiation that is only declared, each one.
*/
bool
cx_is_definition(
    CXCursor _cursor
)
{
    const CXCursorKind kind = clang_getCursorKind(_cursor);

    // it has no other declaration; or it says what stands for a body
    if ( (kind == CXCursor_MacroDefinition) ||
         (cx_has_no_body(_cursor)) )
    {
        return true;
    }

    return ( (clang_isCursorDefinition(_cursor) != 0u)                  &&
             ( (kind != CXCursor_UnexposedDecl) ||
               (cx_unexposed_kind(_cursor) != CXCursor_FunctionDecl) )  &&
             ( (!cx_is_record(kind)) ||
               (!cx_begins_with(cx_instantiation_text(_cursor),
                                "extern")) ) );
}

/**
 * @brief The declaration a friend declaration makes.
 *
 * @param[in] _cursor  the friend declaration's cursor.
 * @return the function's or the template's; a null cursor where it only names a
 *         type.
 */
static
CXCursor
cx_befriended(
    CXCursor _cursor
)
{
    // a type's name comes as references
    for (const CXCursor child : cx_children(_cursor))
    {
        // the one thing it declares
        if (clang_isDeclaration(clang_getCursorKind(child)))
        {
            return child;
        }
    }

    return clang_getNullCursor();
}

/**
 * @brief The type a friend declaration names, as it is written.
 *
 * @param[in] _cursor  the cursor of a friend declaration that makes none.
 * @return the type, as `n::S<int>`.
 */
static
std::string
cx_friend_type(
    CXCursor _cursor
)
{
    std::string text = cx_print(_cursor,
                                false,
                                false);

    // the words before the type, which come in this order
    for (const char* const word : { "friend ",
                                    "typename ",
                                    "class ",
                                    "struct ",
                                    "union ",
                                    "enum " })
    {
        // those it has
        if (cx_begins_with(text,
                           word))
        {
            text.erase(0u,
                       std::string(word).size());
        }
    }

    return text;
}


//==============================================================================
// 5.  NAMES AND TYPES
//==============================================================================

/**
 * @brief The last name of a qualified one, without template arguments.
 *
 * @param[in] _name  the name, as `n::S<int>::type<char>`.
 * @return the last of it, as `type`; the whole of a name that has no `::`.
 */
static
std::string
cx_last_name(
    const std::string& _name
)
{
    std::size_t start = 0u;
    std::size_t end   = _name.size();
    std::size_t at    = 0u;

    // over the arguments, whose own :: do not count
    while (at < _name.size())
    {
        // arguments end a name, and a :: begins the next
        if (_name[at] == '<')
        {
            end = at;
            at  = cx_past_brackets(_name,
                                   at);
        }
        else if (_name.compare(at, 2u, "::") == 0)
        {
            at   += 2u;
            start = at;
            end   = _name.size();
        }
        else
        {
            ++at;
        }
    }

    return _name.substr(start,
                        end - start);
}

/**
 * @brief The name of a template of conversion functions.
 *
 * @param[in] _cursor  the template's cursor.
 * @return its name as it is written, `operator T`; the compiler's own spelling
 *         has the parameter's number for it.
 */
static
std::string
cx_conversion_name(
    CXCursor _cursor
)
{
    const std::string text  = cx_print(_cursor,
                                       false,
                                       false);
    const std::size_t start = text.find("operator ",
                                        cx_past_brackets(text,
                                                         text.find('<')));
    const std::size_t end   = text.find("()",
                                        start);

    // a conversion function's list of parameters is the empty one
    return ( (start != std::string::npos) &&
             (end != std::string::npos) )
        ? text.substr(start,
                      end - start)
        : cx_to_string(clang_getCursorSpelling(_cursor));
}

/**
 * @brief The name a using declaration brings in.
 *
 * @param[in] _cursor  the using declaration's cursor.
 * @return the last name of what it names; the compiler's own spelling of one
 *         that inherits constructors is the class it stands in.
 */
static
std::string
cx_using_name(
    CXCursor _cursor
)
{
    const std::string name = cx_to_string(clang_getCursorSpelling(_cursor));
    std::string       last = cx_last_name(cx_print(_cursor,
                                                   false,
                                                   false));
    std::size_t       end  = 0u;

    // an operator's holds more than a name's characters
    if (cx_begins_with(name,
                       "operator"))
    {
        return name;
    }

    // a pack's has an ellipsis after it
    while ( (end < last.size()) &&
            (cx_is_name_character(last[end])) )
    {
        ++end;
    }

    last.erase(end);

    return last;
}

/**
 * @brief The name in an expression that waits for a template's arguments, which
 *        the compiler does not spell.
 *
 * @param[in] _cursor  the cursor of a reference, or of a call.
 * @return the name as it is written: the last of `T::name<int>`, of `t.name` or
 *         of `t->name`; a call's is its function's. Empty where a call's
 *         function is an expression of its own.
 */
static
std::string
cx_dependent_name(
    CXCursor _cursor
)
{
    const std::string text = cx_extent_text(_cursor);
    std::size_t       at   = 0u;
    std::size_t       last = 0u;

    // the expression called is the first thing a call holds
    if (clang_getCursorKind(_cursor) == CXCursor_CallExpr)
    {
        const std::vector<CXCursor> children = cx_children(_cursor);
        const CXCursorKind          kind     = (children.empty())
            ? CXCursor_InvalidCode
            : clang_getCursorKind(children.front());

        return ( (kind == CXCursor_MemberRefExpr) ||
                 (kind == CXCursor_DeclRefExpr) )
            ? cx_cursor_spelling(children.front())
            : std::string();
    }

    // after the last point or arrow that is in no bracket
    while (at < text.size())
    {
        const bool arrow = (text.compare(at, 2u, "->") == 0);

        // what comes before it is an expression of its own
        if ( (arrow) ||
             (text[at] == '.') )
        {
            at  += (arrow) ? 2u : 1u;
            last = at;
        }
        else
        {
            at = ( (text[at] == '(')  ||
                   (text[at] == '[')  ||
                   (text[at] == '{') )
                ? cx_past_brackets(text,
                                   at)
                : (at + 1u);
        }
    }

    std::string name = cx_last_name(text.substr(last));

    // t.template name<int>()
    name.erase(0u,
               name.rfind(' ') + 1u);

    return name;
}

/*
cx_cursor_spelling
  libclang's own spelling serves for most. A using directive and a friend have
none, nor has what waits for a template's arguments; a base's is its type; a
constructor's or a destructor's has its class template's parameters after it.
*/
std::string
cx_cursor_spelling(
    CXCursor _cursor
)
{
    const CXCursorKind plain = cx_plain_kind(_cursor);
    std::string        name;

    // a record, an enumeration or a namespace without a name
    if (clang_Cursor_isAnonymous(_cursor))
    {
        return name;
    }

    switch (clang_getCursorKind(_cursor))
    {
        case CXCursor_UsingDirective:
        {
            name = cx_print(_cursor,
                            false,
                            false);
            name.erase(0u,
                       name.rfind(' ') + 1u);

            return cx_last_name(name);
        }

        case CXCursor_UsingDeclaration:
        {
            return cx_using_name(_cursor);
        }

        case CXCursor_CXXBaseSpecifier:
        {
            return cx_last_name(cx_type_spelling(_cursor));
        }

        case CXCursor_FriendDecl:
        {
            const CXCursor made = cx_befriended(_cursor);

            return (clang_Cursor_isNull(made))
                ? cx_last_name(cx_friend_type(_cursor))
                : cx_cursor_spelling(made);
        }

        case CXCursor_CallExpr:
        case CXCursor_MemberRefExpr:
        case CXCursor_DeclRefExpr:
        {
            name = cx_to_string(clang_getCursorSpelling(_cursor));

            return (name.empty()) ? cx_dependent_name(_cursor)
                                  : name;
        }

        case CXCursor_FunctionTemplate:
        {
            // spelled by its parameter's number
            if (plain == CXCursor_ConversionFunction)
            {
                return cx_conversion_name(_cursor);
            }

            break;
        }

        default:
        {
            break;
        }
    }

    name = cx_to_string(clang_getCursorSpelling(_cursor));

    // an unnamed record that a typedef names, which only LLVM 14 leaves out
    if ( (name.empty()) &&
         (cx_is_record(plain)) )
    {
        name = cx_last_name(cx_to_string(
            clang_getTypeSpelling(clang_getCursorType(_cursor))));
    }

    // S<T> and ~S<T>, of a template S
    if ( (plain == CXCursor_Constructor) ||
         (plain == CXCursor_Destructor) )
    {
        name.erase((std::min)(name.find('<'),
                              name.size()));
    }

    return name;
}

/**
 * @brief A class template's name, or a partial specialization's, qualified and
 *        with its parameters or arguments.
 *
 * @param[in] _cursor  the template's cursor.
 * @return the name, as `n::Outer<T>::S<U>`; libclang gives a template no type
 *         to read it from, and a specialization one that numbers its
 *         parameters.
 */
static
std::string
cx_template_type(
    CXCursor _cursor
)
{
    std::string name  = cx_to_string(clang_getCursorDisplayName(_cursor));
    CXCursor    scope = clang_getCursorSemanticParent(_cursor);

    // outwards, to the translation unit
    while ( (!clang_Cursor_isNull(scope)) &&
            (clang_isDeclaration(clang_getCursorKind(scope))) )
    {
        const std::string outer = (clang_Cursor_isAnonymous(scope))
            ? std::string("(anonymous namespace)")
            : cx_to_string(clang_getCursorDisplayName(scope));

        // a linkage block and an inline namespace are not written in a type
        if ( (!outer.empty()) &&
             (!clang_Cursor_isInlineNamespace(scope)) )
        {
            name = outer + "::" + name;
        }

        scope = clang_getCursorSemanticParent(scope);
    }

    return name;
}

/**
 * @brief The type a template of aliases names.
 *
 * @param[in] _cursor  the template's cursor.
 * @return the type of the alias it holds, after its parameters.
 */
static
std::string
cx_alias_template_type(
    CXCursor _cursor
)
{
    // the parameters come first
    for (const CXCursor child : cx_children(_cursor))
    {
        // the alias
        if (clang_getCursorKind(child) == CXCursor_TypeAliasDecl)
        {
            return cx_type_spelling(child);
        }
    }

    return std::string();
}

/*
cx_type_spelling
  A cursor's own type serves for most. A typedef's is the typedef itself, so the
type under it is asked for; an unnamed record's is made of its place, and is
left out.
*/
std::string
cx_type_spelling(
    CXCursor _cursor
)
{
    // what has no name, though a variable of it has a type
    if (clang_Cursor_isAnonymous(_cursor))
    {
        return std::string();
    }

    switch (clang_getCursorKind(_cursor))
    {
        // itself, which the compiler numbers where it has no name
        case CXCursor_TemplateTypeParameter:
        {
            return cx_cursor_spelling(_cursor);
        }

        case CXCursor_TypedefDecl:
        case CXCursor_TypeAliasDecl:
        {
            return cx_to_string(clang_getTypeSpelling(
                clang_getTypedefDeclUnderlyingType(_cursor)));
        }

        case CXCursor_TypeAliasTemplateDecl:
        {
            return cx_alias_template_type(_cursor);
        }

        case CXCursor_ClassTemplate:
        case CXCursor_ClassTemplatePartialSpecialization:
        {
            return cx_template_type(_cursor);
        }

        case CXCursor_InclusionDirective:
        {
            const CXFile file = clang_getIncludedFile(_cursor);

            return (file != nullptr) ? cx_to_string(clang_getFileName(file))
                                     : std::string();
        }

        case CXCursor_NamespaceAlias:
        {
            const std::string text = cx_print(_cursor,
                                              false,
                                              false);
            const std::size_t at   = text.find(" = ");

            return (at != std::string::npos) ? text.substr(at + 3u)
                                             : std::string();
        }

        case CXCursor_FriendDecl:
        {
            const CXCursor made = cx_befriended(_cursor);

            return (clang_Cursor_isNull(made)) ? cx_friend_type(_cursor)
                                               : cx_type_spelling(made);
        }

        default:
        {
            break;
        }
    }

    const std::string type =
        cx_to_string(clang_getTypeSpelling(clang_getCursorType(_cursor)));

    // the compiler's own words for what has no type yet, or no type of its own:
    // <dependent type>, <overloaded function type> and the like
    if (cx_begins_with(type,
                       "<"))
    {
        return std::string();
    }

    // what no declaration says is not in a function's type
    return ( (cx_is_function(clang_getCursorKind(_cursor))) &&
             (cx_is_noexcept_implied(_cursor)) )
        ? cx_without_noexcept(type)
        : type;
}

/*
cx_raw_comment
  libclang's, whole.
*/
std::string
cx_raw_comment(
    CXCursor _cursor
)
{
    return cx_to_string(clang_Cursor_getRawCommentText(_cursor));
}


//==============================================================================
// 6.  LOCATIONS
//==============================================================================

/**
 * @brief Finds a cursor's name in the text it covers.
 *
 * @param[in]     _cursor  the cursor.
 * @param[in]     _end     the end of its extent.
 * @param[in,out] _place   where the compiler puts the cursor; where its name
 *                         begins, when that is further on.
 * @return the name's length; 0 where the cursor has none, or it is not written,
 *         as when a macro makes it.
 *
 * Most cursors stand at their names. A using directive, a friend, a base and an
 * #include stand before it, so it is looked for from there.
 */
static
unsigned
cx_find_name(
    CXCursor      _cursor,
    const DPlace& _end,
    DPlace&       _place
)
{
    const std::string name = cx_cursor_spelling(_cursor);
    const std::string text = cx_file_text(_cursor,
                                          _place,
                                          cx_length(_place,
                                                    _end));
    std::size_t       at   = 0u;
    std::size_t       end  = 0u;

    // the first place where the name stands, and not as the end of another
    while ( (!name.empty()) &&
            (at < text.size()) )
    {
        end = cx_past_name(text,
                           at,
                           name);

        // found
        if ( (end > at) &&
             ( (at == 0u)                         ||
               (!cx_is_name_character(text[at]))  ||
               (!cx_is_name_character(text[at - 1u])) ) )
        {
            break;
        }

        ++at;
    }

    // none, or not written
    if ( (name.empty()) ||
         (at >= text.size()) )
    {
        return 0u;
    }

    const std::size_t line = text.rfind('\n',
                                        at);

    // the lines passed on the way, and the last one's own columns
    for (std::size_t passed = 0u; passed < at; ++passed)
    {
        _place.m_line += (text[passed] == '\n') ? 1u : 0u;
    }

    _place.m_column  = (line == std::string::npos)
        ? (_place.m_column + static_cast<unsigned>(at))
        : static_cast<unsigned>(at - line);
    _place.m_offset += static_cast<unsigned>(at);

    return static_cast<unsigned>(end - at);
}

/*
cx_source_location
  A column has 16 bits in the symbol model, and a line of generated code may be
longer.
*/
DSourceLocation
cx_source_location(
    CXCursor           _cursor,
    DClangSpan         _span,
    const DSymbolSink& _sink
)
{
    const bool          whole  = (_span == DClangSpan::whole);
    const CXSourceRange extent = clang_getCursorExtent(_cursor);
    const DPlace        end    = cx_place(clang_getRangeEnd(extent));
    DPlace              place  =
        cx_place((whole) ? clang_getRangeStart(extent)
                         : clang_getCursorLocation(_cursor));

    // in no file: a macro of the compiler's, or of its command line's
    if (place.m_file == nullptr)
    {
        return DSourceLocation();
    }

    const unsigned length = (whole) ? cx_length(place,
                                                end)
                                    : cx_find_name(_cursor,
                                                   end,
                                                   place);

    return DSourceLocation(
        _sink.intern(cx_to_string(clang_getFileName(place.m_file))),
        static_cast<re_std::uint32_t>(place.m_line),
        static_cast<re_std::uint16_t>((std::min)(place.m_column,
                                                 0xFFFFu)),
        static_cast<re_std::uint32_t>(place.m_offset),
        static_cast<re_std::uint32_t>(length));
}


//==============================================================================
// 7.  IDENTITY
//==============================================================================

/*
cx_stable_id
  A translation unit is its file. libclang's name for a friend declaration or a
static assertion is `c:` alone, which is every other's too, so it counts for
none.
*/
re_std::uint64_t
cx_stable_id(
    CXCursor _cursor
)
{
    const CXCursorKind kind = clang_getCursorKind(_cursor);
    std::string        text = cx_to_string(clang_getCursorUSR(_cursor));

    // named by its file
    if (clang_isTranslationUnit(kind) != 0u)
    {
        text = cx_to_string(clang_getCursorSpelling(_cursor));
    }

    // no name across translation units: its place stands for it
    if ( (text.empty()) ||
         (text == "c:") )
    {
        const DPlace place = cx_place(clang_getCursorLocation(_cursor));

        text  = (place.m_file != nullptr)
            ? cx_to_string(clang_getFileName(place.m_file))
            : std::string();
        text += '@';
        text += std::to_string(place.m_offset);
        text += '@';
        text += std::to_string(static_cast<int>(kind));
        text += '@';
        text += cx_cursor_spelling(_cursor);
    }

    return d_hash_fnv1a64_bytes(D_HASH_FNV1A64_BASIS,
                                text.data(),
                                text.size());
}

/**
 * @brief The declaration a cursor names through the references it holds.
 *
 * @param[in] _cursor  the cursor, of a declaration that qualifies what it
 *                     names, each part a reference of its own.
 * @param[in] _name    the last name of what it names.
 * @return the declaration that the last reference to the name refers to; a null
 *         cursor where none does.
 */
static
CXCursor
cx_named(
    CXCursor           _cursor,
    const std::string& _name
)
{
    CXCursor found = clang_getNullCursor();

    // the qualifiers come first, and a template's arguments last
    for (const CXCursor child : cx_children(_cursor))
    {
        const CXCursor named = clang_getCursorReferenced(child);

        // the name itself
        if ( (!clang_Cursor_isNull(named)) &&
             (cx_to_string(clang_getCursorSpelling(named)) == _name) )
        {
            found = named;
        }
    }

    return found;
}

/*
cx_target_id
  Where libclang refers to a set of overloads, the set has one identity only
when it holds one function.
*/
re_std::uint64_t
cx_target_id(
    CXCursor _cursor
)
{
    CXCursor target = clang_getNullCursor();

    switch (clang_getCursorKind(_cursor))
    {
        case CXCursor_CXXBaseSpecifier:
        case CXCursor_UsingDeclaration:
        case CXCursor_CallExpr:
        case CXCursor_MemberRef:
        case CXCursor_MemberRefExpr:
        case CXCursor_DeclRefExpr:
        {
            target = clang_getCursorReferenced(_cursor);

            break;
        }

        case CXCursor_UsingDirective:
        {
            target = cx_named(_cursor,
                              cx_cursor_spelling(_cursor));

            break;
        }

        case CXCursor_NamespaceAlias:
        {
            target = cx_named(_cursor,
                              cx_last_name(cx_type_spelling(_cursor)));

            break;
        }

        case CXCursor_FriendDecl:
        {
            target = cx_befriended(_cursor);

            // a type, which it only names
            if (clang_Cursor_isNull(target))
            {
                target = cx_named(_cursor,
                                  cx_cursor_spelling(_cursor));
            }

            break;
        }

        default:
        {
            break;
        }
    }

    // a set of overloads
    if ( (clang_getCursorKind(target) == CXCursor_OverloadedDeclRef) &&
         (clang_getNumOverloadedDecls(target) == 1u) )
    {
        target = clang_getOverloadedDecl(target,
                                         0u);
    }

    // several of them, or nothing known, for which libclang may give the cursor
    // itself
    if ( (clang_Cursor_isNull(target))                ||
         (clang_equalCursors(target, _cursor) != 0u)  ||
         (!clang_isDeclaration(clang_getCursorKind(target))) )
    {
        return 0u;
    }

    return cx_stable_id(cx_written(target));
}


//==============================================================================
// 8.  QUALIFIERS
//==============================================================================

// DPrinted
//   struct: a printed declaration, read from left to right for its qualifiers.
struct DPrinted
{
    const std::string& m_text;        // the declaration
    const std::string& m_name;        // what it declares; empty for nothing
    std::size_t        m_at;          // how far it is read
    re_std::uint64_t   m_qualifiers;  // those found so far
    std::string        m_word;        // the word just passed, if it was one
    bool               m_parameters;  // the function's parameters are passed
    bool               m_result;      // a trailing return type or a constraint
                                      // is being read, whose words are its own
};

/**
 * @brief The qualifier a specifier is, wherever in a declaration it stands.
 *
 * @param[in] _word  the word.
 * @return the qualifier's bit; none for a word that is no specifier.
 */
static
re_std::uint64_t
cx_specifier(
    const std::string& _word
)
{
    // DSpecifier
    //   struct: a word, and the qualifier it is.
    struct DSpecifier
    {
        const char*      m_word;
        re_std::uint64_t m_qualifier;
    };

    static const DSpecifier specifiers[] =
    {
        { "static",    qualifier::static_ },
        { "extern",    qualifier::extern_ },
        { "inline",    qualifier::inline_ },
        { "virtual",   qualifier::virtual_ },
        { "explicit",  qualifier::explicit_ },
        { "mutable",   qualifier::mutable_ },
        { "constexpr", qualifier::constexpr_ },
        { "consteval", qualifier::consteval_ },
        { "constinit", qualifier::constinit_ },
        { "_Noreturn", qualifier::noreturn_ }
    };

    // the ten of them
    for (const DSpecifier& specifier : specifiers)
    {
        // this one
        if (_word == specifier.m_word)
        {
            return specifier.m_qualifier;
        }
    }

    return qualifier::none;
}

/**
 * @brief The qualifier that a word after a function's parameters is.
 *
 * @param[in] _word    the word.
 * @param[in] _result  whether it stands in a trailing return type or a
 *                     constraint, whose const and volatile are not the
 *                     function's.
 * @return the qualifier's bit; none for another word.
 */
static
re_std::uint64_t
cx_member_qualifier(
    const std::string& _word,
    bool               _result
)
{
    // the function's own cv-qualifiers come before either
    if (!_result)
    {
        // const, or volatile
        if (_word == "const")
        {
            return qualifier::const_;
        }
        else if (_word == "volatile")
        {
            return qualifier::volatile_;
        }
    }

    // and what a virtual function says of the one it overrides, after both
    if (_word == "override")
    {
        return qualifier::override_;
    }
    else if (_word == "final")
    {
        return qualifier::final_;
    }

    return qualifier::none;
}

/**
 * @brief Reads a word of a printed declaration.
 *
 * @param[in,out] _printed  the declaration, where a word begins; then after the
 *                          word, and after the function's parameters too where
 *                          it is the function's name.
 */
static
void
cx_read_word(
    DPrinted& _printed
)
{
    const std::string& text = _printed.m_text;
    const std::size_t  name = (_printed.m_parameters)
        ? _printed.m_at
        : cx_past_name(text,
                       _printed.m_at,
                       _printed.m_name);
    std::size_t        end  = _printed.m_at;

    // the function's name, but not the same name in its return type
    if (name > _printed.m_at)
    {
        const std::size_t list = ( (name < text.size()) &&
                                   (text[name] == '<') )
            ? cx_past_brackets(text,
                               name)
            : name;

        // which its parameters follow, after its template arguments
        if ( (list < text.size()) &&
             (text[list] == '(') )
        {
            _printed.m_parameters = true;
            _printed.m_at         = cx_past_brackets(text,
                                                     list);
            _printed.m_word.clear();

            return;
        }
    }

    // any other word
    while ( (end < text.size()) &&
            (cx_is_name_character(text[end])) )
    {
        ++end;
    }

    // a character that is no name's, as the ~ of a destructor's class
    end = (std::max)(end,
                     _printed.m_at + 1u);
    _printed.m_word = text.substr(_printed.m_at,
                                  end - _printed.m_at);
    _printed.m_at   = end;
    _printed.m_qualifiers |= cx_specifier(_printed.m_word);

    // those only a function has
    if (_printed.m_parameters)
    {
        _printed.m_qualifiers |= cx_member_qualifier(_printed.m_word,
                                                     _printed.m_result);
    }

    // a constraint, which the rest belongs to
    if (_printed.m_word == "requires")
    {
        _printed.m_result = true;
    }

    return;
}

/**
 * @brief Reads a bracket of a printed declaration.
 *
 * @param[in,out] _printed  the declaration, at the bracket; inside it, where it
 *                          is a declarator's own, and after what it opens for
 *                          any other.
 *
 * What it opens is read for two things: an `explicit(false)`, which is no
 * explicit, and an attribute that a function does not return. The space before
 * a declarator's own bracket, as in `int (*f(void))(int)`, tells it from a list
 * of parameters or arguments, which the compiler prints with none.
 */
static
void
cx_read_bracket(
    DPrinted& _printed
)
{
    const std::string& text  = _printed.m_text;
    const std::size_t  begin = _printed.m_at;
    const std::size_t  end   = cx_past_brackets(text,
                                                begin);
    const std::string  held  = text.substr(begin,
                                           end - begin);
    const char         lead  = (begin > 0u) ? text[begin - 1u] : ' ';

    // a declarator's
    if ( (text[begin] == '(')  &&
         (!_printed.m_result)  &&
         ( (lead == ' ')  ||
           (lead == '(')  ||
           (lead == '*')  ||
           (lead == '&') ) )
    {
        _printed.m_at += 1u;

        return;
    }

    // a condition that does not hold
    if ( (_printed.m_word == "explicit") &&
         (held == "(false)") )
    {
        _printed.m_qualifiers &= ~qualifier::explicit_;
    }

    // [[noreturn]], or the same in GCC's or Microsoft's spelling
    if ( ( (text[begin] == '[')                  ||
           (_printed.m_word == "__attribute__")  ||
           (_printed.m_word == "__declspec") ) &&
         ( (cx_has_word(held,
                        "noreturn")) ||
           (cx_has_word(held,
                        "__noreturn__")) ) )
    {
        _printed.m_qualifiers |= qualifier::noreturn_;
    }

    _printed.m_at = end;
    _printed.m_word.clear();

    return;
}

/**
 * @brief The qualifiers a printed function or variable shows.
 *
 * @param[in] _text  the declaration, as the compiler prints it with its
 *                   attributes.
 * @param[in] _name  the name it declares; empty where it has none.
 * @return a set of qualifier's bits: its specifiers, and a function's
 *         qualifiers after its parameters. What its type says, const among it,
 *         and noexcept, are not read here.
 *
 * One pass, over whole brackets: what stands in a template's head, a list of
 * parameters or an initializer is not the declaration's own.
 */
static
re_std::uint64_t
cx_printed_qualifiers(
    const std::string& _text,
    const std::string& _name
)
{
    DPrinted printed = { _text,
                         _name,
                         0u,
                         qualifier::none,
                         std::string(),
                         false,
                         false };

    // to the end, or to an initializer
    while (printed.m_at < _text.size())
    {
        const char c = _text[printed.m_at];

        // a declaration's own words, and what is not
        if ( (cx_is_name_character(c)) ||
             (c == '~') )
        {
            cx_read_word(printed);
        }
        else if ( (c == '(')  ||
                  (c == '[')  ||
                  (c == '{')  ||
                  ( (c == '<') &&
                    (!printed.m_word.empty()) ) )
        {
            cx_read_bracket(printed);
        }
        else if ( (c == '"') ||
                  (c == '\'') )
        {
            printed.m_at = cx_past_quotes(_text,
                                          printed.m_at);
        }
        else if (_text.compare(printed.m_at, 2u, "->") == 0)
        {
            printed.m_result = true;
            printed.m_at    += 2u;
        }
        else if ( (c == '&')              &&
                  (printed.m_parameters)  &&
                  (!printed.m_result) )
        {
            const bool pair =
                (_text.compare(printed.m_at, 2u, "&&") == 0);

            printed.m_qualifiers |= (pair) ? qualifier::rvalue_ref
                                           : qualifier::lvalue_ref;
            printed.m_at         += (pair) ? 2u : 1u;
        }
        else if (_text.compare(printed.m_at, 2u, "= ") == 0)
        {
            const std::string rest = _text.substr(printed.m_at + 2u);

            // a variable's initializer, or what stands for a function's body
            if (printed.m_parameters)
            {
                printed.m_qualifiers |=
                    (cx_begins_with(rest, "0"))       ? qualifier::pure_virtual
                  : (cx_begins_with(rest, "default")) ? qualifier::defaulted_
                  : (cx_begins_with(rest, "delete"))  ? qualifier::deleted_
                                                      : qualifier::none;
            }

            break;
        }
        else
        {
            printed.m_at += 1u;
        }
    }

    return printed.m_qualifiers;
}

/**
 * @brief The qualifiers of a type.
 *
 * @param[in] _type  the type.
 * @return a set of qualifier's bits: const, volatile, restrict and _Atomic at
 *         its top, an array's being its elements', and a reference's kind.
 */
static
re_std::uint64_t
cx_type_qualifiers(
    CXType _type
)
{
    CXType           type       = clang_getCanonicalType(_type);
    re_std::uint64_t qualifiers = qualifier::none;
    CXType           element    = clang_getArrayElementType(type);

    // an array of const elements is const, however many dimensions it has
    while (element.kind != CXType_Invalid)
    {
        type    = element;
        element = clang_getArrayElementType(type);
    }

    qualifiers |= (clang_isConstQualifiedType(type) != 0u)
        ? qualifier::const_
        : qualifier::none;
    qualifiers |= (clang_isVolatileQualifiedType(type) != 0u)
        ? qualifier::volatile_
        : qualifier::none;
    qualifiers |= (clang_isRestrictQualifiedType(type) != 0u)
        ? qualifier::restrict_
        : qualifier::none;
    qualifiers |= (type.kind == CXType_Atomic)
        ? qualifier::atomic_
        : qualifier::none;
    qualifiers |= (type.kind == CXType_LValueReference)
        ? qualifier::lvalue_ref
        : qualifier::none;
    qualifiers |= (type.kind == CXType_RValueReference)
        ? qualifier::rvalue_ref
        : qualifier::none;

    return qualifiers;
}

/**
 * @brief Whether a function is declared not to throw.
 *
 * @param[in] _cursor  the function's cursor.
 * @param[in] _text    the function, printed.
 * @param[in] _cpp17   whether the buffer was read as C++17 or later.
 * @return true when it is, by a specification that holds.
 *
 * libclang tells a condition from none, but not whether it holds. From C++17
 * the exception specification is part of the function's type, whose canonical
 * form has it only where it holds, or where a template's arguments decide.
 */
static
bool
cx_is_noexcept(
    CXCursor           _cursor,
    const std::string& _text,
    bool               _cpp17
)
{
    // said by no one
    if (cx_is_noexcept_implied(_cursor))
    {
        return false;
    }

    switch (clang_getCursorExceptionSpecificationType(_cursor))
    {
        // noexcept; throw(), which is the same; and Microsoft's nothrow
        case CXCursor_ExceptionSpecificationKind_BasicNoexcept:
        case CXCursor_ExceptionSpecificationKind_DynamicNone:
        case CXCursor_ExceptionSpecificationKind_NoThrow:
        {
            return true;
        }

        case CXCursor_ExceptionSpecificationKind_ComputedNoexcept:
        {
            const std::string type = cx_to_string(clang_getTypeSpelling(
                clang_getCanonicalType(clang_getCursorType(_cursor))));

            return (_cpp17)
                ? cx_has_word(type,
                              "noexcept")
                : (_text.find("noexcept(false)") == std::string::npos);
        }

        default:
        {
            break;
        }
    }

    return false;
}

/**
 * @brief Whether a variable's declaration has the word inline, which the
 *        compiler does not print.
 *
 * @param[in] _cursor  the variable's cursor.
 * @return true when it stands between the declaration's start and the name.
 */
static
bool
cx_is_inline_variable(
    CXCursor _cursor
)
{
    const CXSourceRange extent = clang_getCursorExtent(_cursor);
    const DPlace        begin  = cx_place(clang_getRangeStart(extent));
    const DPlace        end    = cx_place(clang_getCursorLocation(_cursor));

    // nothing before the name, or a macro's making
    if (cx_length(begin,
                  end) == 0u)
    {
        return false;
    }

    const DTokens tokens(_cursor,
                         clang_getRangeStart(extent),
                         clang_getCursorLocation(_cursor));

    // tokens, so that a comment's inline is no specifier
    for (unsigned at = 0u; at < tokens.m_count; ++at)
    {
        // the word itself
        if (tokens.text(at) == "inline")
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief The qualifiers of a variable, a member, a parameter or a template's
 *        parameter.
 *
 * @param[in] _cursor  the cursor.
 * @return a set of qualifier's bits.
 */
static
re_std::uint64_t
cx_variable_qualifiers(
    CXCursor _cursor
)
{
    const int        kind       = cx_kind(_cursor);
    re_std::uint64_t qualifiers =
        cx_type_qualifiers(clang_getCursorType(_cursor)) |
        cx_printed_qualifiers(cx_print(_cursor,
                                       true,
                                       false),
                              cx_cursor_spelling(_cursor));

    // a static member, which its definition outside the class does not say
    if ( (kind == CXCursor_VarDecl) &&
         (cx_is_record(
             clang_getCursorKind(clang_getCursorSemanticParent(_cursor)))) )
    {
        qualifiers |= qualifier::static_;
    }

    // C has no inline variables, nor any other cursor
    if ( (kind == CXCursor_VarDecl) &&
         (cx_is_inline_variable(_cursor)) )
    {
        qualifiers |= qualifier::inline_;
    }

    return qualifiers;
}

/**
 * @brief Whether a function's type says that it does not return.
 *
 * @param[in] _cursor  the function's cursor.
 * @return true for a function given GCC's attribute, which the compiler makes
 *         part of its type and prints nowhere else.
 */
static
bool
cx_is_noreturn_type(
    CXCursor _cursor
)
{
    const std::string attribute = "__attribute__((noreturn))";
    const CXType      type      = clang_getCursorType(_cursor);

    // the attribute of a function whose pointer this one returns stands there
    // too
    return ( (cx_ends_with(cx_to_string(clang_getTypeSpelling(type)),
                           attribute)) &&
             (!cx_ends_with(cx_to_string(clang_getTypeSpelling(
                                clang_getResultType(type))),
                            attribute)) );
}

/**
 * @brief The qualifiers of a function.
 *
 * @param[in] _cursor  the function's cursor.
 * @param[in] _cpp17   whether the buffer was read as C++17 or later.
 * @return a set of qualifier's bits.
 *
 * The text says what this declaration does; libclang says what the function is
 * by its other declarations and by those it overrides.
 */
static
re_std::uint64_t
cx_function_qualifiers(
    CXCursor _cursor,
    bool     _cpp17
)
{
    const std::string text       = cx_print(_cursor,
                                            true,
                                            true);
    re_std::uint64_t  qualifiers =
        cx_printed_qualifiers(text,
                              cx_cursor_spelling(_cursor));

    qualifiers |= (clang_CXXMethod_isStatic(_cursor) != 0u)
        ? qualifier::static_
        : qualifier::none;
    qualifiers |= (clang_CXXMethod_isVirtual(_cursor) != 0u)
        ? qualifier::virtual_
        : qualifier::none;
    qualifiers |= (clang_CXXMethod_isPureVirtual(_cursor) != 0u)
        ? qualifier::pure_virtual
        : qualifier::none;
    qualifiers |= (clang_CXXMethod_isConst(_cursor) != 0u)
        ? qualifier::const_
        : qualifier::none;
    qualifiers |= (cx_is_noexcept(_cursor,
                                  text,
                                  _cpp17))
        ? qualifier::noexcept_
        : qualifier::none;
    qualifiers |= (cx_is_noreturn_type(_cursor)) ? qualifier::noreturn_
                                                 : qualifier::none;

    return qualifiers;
}

/**
 * @brief Whether a record is final.
 *
 * @param[in] _cursor  the record's cursor.
 * @return true when it is.
 */
static
bool
cx_is_final_record(
    CXCursor _cursor
)
{
    // an attribute, as libclang has it
    for (const CXCursor child : cx_children(_cursor))
    {
        // which only the record itself has among its children
        if (clang_getCursorKind(child) == CXCursor_CXXFinalAttr)
        {
            return true;
        }
    }

    return false;
}

/*
cx_access_specifier
  libclang's values, one for one, but only where they mean something: it calls a
template's parameters public, a friend, and whatever it finds a fault in.
*/
re_std::uint8_t
cx_access_specifier(
    CXCursor _cursor
)
{
    const CXCursorKind kind  = clang_getCursorKind(_cursor);
    CXCursor           scope = clang_getCursorSemanticParent(_cursor);

    // an enumerator has its enumeration's
    if (clang_getCursorKind(scope) == CXCursor_EnumDecl)
    {
        scope = clang_getCursorSemanticParent(scope);
    }

    // neither a base nor a member
    if ( (kind != CXCursor_CXXBaseSpecifier) &&
         ( (kind == CXCursor_FriendDecl)                 ||
           (kind == CXCursor_TemplateTypeParameter)      ||
           (kind == CXCursor_NonTypeTemplateParameter)   ||
           (kind == CXCursor_TemplateTemplateParameter)  ||
           (!cx_is_record(clang_getCursorKind(scope))) ) )
    {
        return access_specifier::unspecified;
    }

    switch (clang_getCXXAccessSpecifier(_cursor))
    {
        case CX_CXXPublic:
        {
            return access_specifier::public_;
        }

        case CX_CXXProtected:
        {
            return access_specifier::protected_;
        }

        case CX_CXXPrivate:
        {
            return access_specifier::private_;
        }

        default:
        {
            break;
        }
    }

    return access_specifier::unspecified;
}

/*
cx_qualifiers
  Each kind of cursor has qualifiers of its own, but any may be a template and
any may be deprecated.
*/
re_std::uint64_t
cx_qualifiers(
    CXCursor _cursor,
    bool     _cpp17
)
{
    const int        kind       = cx_kind(_cursor);
    re_std::uint64_t qualifiers = qualifier::none;

    // a function; a variable, of any sort; or a record
    if (cx_is_function(kind))
    {
        qualifiers = cx_function_qualifiers(_cursor,
                                            _cpp17);
    }
    else if ( (kind == CXCursor_VarDecl)    ||
              (kind == CXCursor_FieldDecl)  ||
              (kind == CXCursor_ParmDecl)   ||
              (kind == CXCursor_NonTypeTemplateParameter) )
    {
        qualifiers = cx_variable_qualifiers(_cursor);
    }
    else if ( (cx_is_record(kind)) &&
              (cx_is_final_record(_cursor)) )
    {
        qualifiers = qualifier::final_;
    }

    qualifiers |= (cx_is_template(_cursor)) ? qualifier::template_
                                            : qualifier::none;
    qualifiers |=
        (clang_getCursorAvailability(_cursor) == CXAvailability_Deprecated)
        ? qualifier::deprecated_
        : qualifier::none;

    return qualifiers;
}


//==============================================================================
// 9.  SIGNATURES
//==============================================================================

/**
 * @brief Whether a cursor stands in a template, where a constant's value may
 *        wait for the template's arguments.
 *
 * @param[in] _cursor  the cursor.
 * @return true when any scope around it is a template.
 */
static
bool
cx_is_in_template(
    CXCursor _cursor
)
{
    CXCursor scope = clang_getCursorSemanticParent(_cursor);

    // outwards, to the translation unit
    while ( (!clang_Cursor_isNull(scope)) &&
            (clang_isDeclaration(clang_getCursorKind(scope))) )
    {
        // this one
        if (cx_is_template(scope))
        {
            return true;
        }

        scope = clang_getCursorSemanticParent(scope);
    }

    return false;
}

/**
 * @brief An enumerator, with its value.
 *
 * @param[in] _cursor  the enumerator's cursor.
 * @return its name and value, as `green = 1`, whether the value is written or
 *         counted; in a template, what is written.
 */
static
std::string
cx_enumerator_text(
    CXCursor _cursor
)
{
    const CXType type = clang_getCanonicalType(
        clang_getEnumDeclIntegerType(clang_getCursorSemanticParent(_cursor)));

    // its value may be an argument's to give
    if (cx_is_in_template(_cursor))
    {
        return cx_print(_cursor,
                        false,
                        true);
    }

    std::string text = cx_cursor_spelling(_cursor) + " = ";

    // the type under the enumeration says how its bits read
    switch (type.kind)
    {
        case CXType_Bool:
        case CXType_Char_U:
        case CXType_UChar:
        case CXType_Char16:
        case CXType_Char32:
        case CXType_UShort:
        case CXType_UInt:
        case CXType_ULong:
        case CXType_ULongLong:
        case CXType_UInt128:
        {
            text += std::to_string(
                clang_getEnumConstantDeclUnsignedValue(_cursor));

            break;
        }

        default:
        {
            text += std::to_string(clang_getEnumConstantDeclValue(_cursor));

            break;
        }
    }

    return text;
}

/**
 * @brief Takes the template arguments off a constructor's or a destructor's
 *        name, which no declaration of one has.
 *
 * @param[in] _text  the function, printed.
 * @param[in] _name  its name.
 * @return it with `S(int)` for `S<T>(int)`.
 */
static
std::string
cx_without_arguments(
    const std::string& _text,
    const std::string& _name
)
{
    std::size_t at = 0u;

    // to the name that the parameters follow
    while (at < _text.size())
    {
        const std::size_t name = cx_past_name(_text,
                                              at,
                                              _name);
        const std::size_t list = ( (name > at)            &&
                                   (name < _text.size())  &&
                                   (_text[name] == '<') )
            ? cx_past_brackets(_text,
                               name)
            : name;

        // and not to the class that qualifies it
        if ( (list > name)          &&
             (list < _text.size())  &&
             (_text[list] == '(') )
        {
            return _text.substr(0u, name) + _text.substr(list);
        }

        // a longer word that ends as the name does is no name either
        do
        {
            ++at;
        }
        while ( (at < _text.size())                &&
                (cx_is_name_character(_text[at]))  &&
                (cx_is_name_character(_text[at - 1u])) );
    }

    return _text;
}

/**
 * @brief A function, with what some compilers print only as an attribute.
 *
 * @param[in] _cursor  the function's cursor.
 * @return its declaration, `_Noreturn`, `override` and `final` in their places,
 *         without a `noexcept` that it does not say, and with a constructor's
 *         name as it is written; an instance's, which the compiler prints as a
 *         specialization, without the head of one.
 */
static
std::string
cx_function_text(
    CXCursor _cursor
)
{
    const CXCursorKind     kind       = cx_plain_kind(_cursor);
    const std::string      name       = cx_cursor_spelling(_cursor);
    const std::string      whole      = cx_print(_cursor,
                                                 false,
                                                 true);
    const std::string      printed    =
        ( (kind == CXCursor_Constructor) ||
          (kind == CXCursor_Destructor) )
        ? cx_without_arguments(whole,
                               name)
        : whole;
    const std::string      full       = cx_print(_cursor,
                                                 true,
                                                 true);
    const re_std::uint64_t qualifiers =
        cx_printed_qualifiers(full, name) &
        ~cx_printed_qualifiers(printed, name);
    std::string            text       = (cx_is_noexcept_implied(_cursor))
        ? cx_without_noexcept(printed)
        : printed;
    std::string            said;
    std::size_t            at         = text.size();

    // before what stands for a body
    for (const char* const word : { " = 0",
                                    " = default",
                                    " = delete" })
    {
        // which the text ends with
        if (cx_ends_with(text,
                         word))
        {
            at = text.size() - std::string(word).size();
        }
    }

    said += ((qualifiers & qualifier::override_) != 0u) ? " override" : "";
    said += ((qualifiers & qualifier::final_) != 0u)    ? " final"    : "";
    text.insert(at,
                said);

    // C's own, and not an attribute that says the same
    if ( (cx_has_word(full, "_Noreturn")) &&
         (!cx_has_word(text, "_Noreturn")) )
    {
        text.insert(0u,
                    "_Noreturn ");
    }

    // no one wrote this one
    if ( (cx_begins_with(text, "template<> ")) &&
         (cx_is_instance(_cursor)) )
    {
        text.erase(0u,
                   11u);
    }

    return text;
}

/**
 * @brief Puts back what the compiler leaves out of a specialization of a
 *        variable template: its head, and the arguments after its name.
 *
 * @param[in] _cursor  the specialization's cursor.
 * @param[in] _text    the variable, printed.
 * @param[in] _name    its name.
 * @return the text, as `template<> int v<char> = 1`; `_text` itself where the
 *         file does not show them, as when a macro writes them.
 */
static
std::string
cx_specialized_text(
    CXCursor           _cursor,
    const std::string& _text,
    const std::string& _name
)
{
    const std::string written = cx_extent_text(_cursor);
    const std::size_t head    = (cx_begins_with(written, "template"))
        ? cx_past_brackets(written,
                           written.find('<'))
        : 0u;
    const std::size_t place   = _text.rfind(_name,
                                            _text.find(" = "));

    // to the name in the file, which its arguments follow
    for (std::size_t at = head; at < written.size(); ++at)
    {
        const std::size_t end = cx_past_name(written,
                                             at,
                                             _name);

        // the name, and not the end of a longer one
        if ( (head > 0u)                   &&
             (place != std::string::npos)  &&
             (end > at)                    &&
             (end < written.size())        &&
             (written[end] == '<')         &&
             (!cx_is_name_character(written[at - 1u])) )
        {
            const std::size_t past = place + _name.size();

            return written.substr(0u, head) + " " +
                   _text.substr(0u, past) +
                   written.substr(end,
                                  cx_past_brackets(written, end) - end) +
                   _text.substr(past);
        }
    }

    return _text;
}

/**
 * @brief A variable, with what some compilers do not print of one.
 *
 * @param[in] _cursor        the variable's cursor.
 * @param[in] _initializers  whether to print its initializer.
 * @return its declaration, `inline` and `constinit` first; a structured
 *         binding's with its names, and each of those by itself.
 */
static
std::string
cx_variable_text(
    CXCursor _cursor,
    bool     _initializers
)
{
    const std::string      name       = cx_cursor_spelling(_cursor);
    std::string            text       = cx_print(_cursor,
                                                 false,
                                                 _initializers);
    const re_std::uint64_t qualifiers = cx_variable_qualifiers(_cursor) &
                                        ~cx_printed_qualifiers(text,
                                                               name);

    // a name that a structured binding binds, of which nothing is printed
    if (text.empty())
    {
        return name;
    }

    // a structured binding, whose names are left out of what is
    if ( (cx_begins_with(name,
                         "[")) &&
         (text.find(name) == std::string::npos) )
    {
        const std::size_t at = (std::min)(text.find(" = "),
                                          text.size());

        // as the compiler prints a reference: `auto &x`
        text.insert(at,
                    ( (at > 0u) &&
                      (cx_is_name_character(text[at - 1u])) ) ? (" " + name)
                                                              : name);
    }

    // the two specifiers that may be left out
    if ((qualifiers & qualifier::constinit_) != 0u)
    {
        text.insert(0u,
                    "constinit ");
    }

    if ((qualifiers & qualifier::inline_) != 0u)
    {
        text.insert(0u,
                    "inline ");
    }

    // a specialization, of those that have no kind of their own
    return ( (clang_getCursorKind(_cursor) == CXCursor_UnexposedDecl)  &&
             (!cx_begins_with(name, "["))                              &&
             (!cx_begins_with(text, CX_TEMPLATE_HEAD))                 &&
             (!cx_is_variable_instance(_cursor)) )
        ? cx_specialized_text(_cursor,
                              text,
                              name)
        : text;
}

/**
 * @brief A base, as it stands in its class's list.
 *
 * @param[in] _cursor  the base's cursor.
 * @return the base, with `virtual` where it is, its access and its type.
 */
static
std::string
cx_base_text(
    CXCursor _cursor
)
{
    const re_std::uint8_t access = cx_access_specifier(_cursor);
    std::string           text   =
        (clang_isVirtualBase(_cursor) != 0u) ? "virtual " : "";

    text += (access == access_specifier::public_)    ? "public "
          : (access == access_specifier::protected_) ? "protected "
          : (access == access_specifier::private_)   ? "private "
                                                     : "";

    return text + cx_type_spelling(_cursor);
}

/**
 * @brief Puts back a record's `final`, which LLVM 14 does not print.
 *
 * @param[in] _text  the record, printed up to its body.
 * @return it with `final` after its name, before the list of its bases; `_text`
 *         itself where it is there already.
 */
static
std::string
cx_with_final(
    const std::string& _text
)
{
    const std::string word = " final";
    std::size_t       at   = 0u;

    // over whole brackets, to the list of bases or the text's end
    while ( (at < _text.size()) &&
            (_text.compare(at, 3u, " : ") != 0) )
    {
        at = ( (_text[at] == '(')  ||
               (_text[at] == '[')  ||
               (_text[at] == '<') ) ? cx_past_brackets(_text,
                                                       at)
                                    : (at + 1u);
    }

    return (cx_ends_with(_text.substr(0u, at),
                         word)) ? _text
                                : (_text.substr(0u, at) + word +
                                   _text.substr(at));
}

/**
 * @brief A scope or a type, without the empty body the compiler prints.
 *
 * @param[in] _cursor  the cursor of a namespace, a record or an enumeration.
 * @return its declaration, up to its body.
 */
static
std::string
cx_scope_text(
    CXCursor _cursor
)
{
    std::string       text = cx_instantiation_text(_cursor);

    // most are as they are printed
    if (text.empty())
    {
        text = cx_print(_cursor,
                        false,
                        false);
    }

    const std::size_t body = text.rfind('{');

    // a declaration alone has none
    if ( (body != std::string::npos) &&
         (text.back() == '}') )
    {
        text.erase(body);
    }

    // nor the space before it
    while ( (!text.empty()) &&
            (text.back() == ' ') )
    {
        text.pop_back();
    }

    return ( (cx_is_record(cx_kind(_cursor))) &&
             (cx_is_final_record(_cursor)) ) ? cx_with_final(text)
                                             : text;
}

/*
cx_signature
  The compiler prints most declarations as they should read; the kinds below are
the ones of which it leaves something out, or puts something in.
*/
std::string
cx_signature(
    CXCursor _cursor,
    bool     _initializers
)
{
    const int kind = cx_kind(_cursor);

    // an enumeration's address stands for its name in the compiler's text
    if (cx_is_using_enum(_cursor))
    {
        const std::string text = cx_extent_text(_cursor);

        return (cx_begins_with(text, "using ")) ? text
                                                : ("using " + text);
    }

    // a function, or a variable in any scope
    if (cx_is_function(kind))
    {
        return cx_function_text(_cursor);
    }
    else if ( (kind == CXCursor_VarDecl) ||
              (kind == CXCursor_FieldDecl) )
    {
        return cx_variable_text(_cursor,
                                _initializers);
    }

    // a scope, or a type
    if ( (cx_is_record(kind))         ||
         (kind == CXCursor_EnumDecl)  ||
         (kind == CXCursor_Namespace) )
    {
        return cx_scope_text(_cursor);
    }

    switch (kind)
    {
        case CXCursor_EnumConstantDecl:
        {
            return cx_enumerator_text(_cursor);
        }

        case CXCursor_CXXBaseSpecifier:
        {
            return cx_base_text(_cursor);
        }

        // the preprocessor's, which the compiler does not print
        case CXCursor_MacroDefinition:
        case CXCursor_InclusionDirective:
        {
            return cx_extent_text(_cursor);
        }

        default:
        {
            break;
        }
    }

    return cx_print(_cursor,
                    false,
                    true);
}


//==============================================================================
// 10.  KINDS
//==============================================================================

// DKind
//   struct: a kind of cursor, and the symbol kind it is.
struct DKind
{
    int              m_cursor;
    re_std::uint16_t m_symbol;
};

// CX_C_KINDS
//   constant: the symbol kinds of what C declares, which C++ shares but for a
// union.
static const DKind CX_C_KINDS[] =
{
    { CXCursor_StructDecl,         symbol_kind::struct_decl },
    { CXCursor_UnionDecl,          symbol_kind::union_decl },
    { CXCursor_EnumDecl,           symbol_kind::enum_decl },
    { CXCursor_EnumConstantDecl,   symbol_kind::enum_constant },
    { CXCursor_FunctionDecl,       symbol_kind::function_decl },
    { CXCursor_FieldDecl,          symbol_kind::field_decl },
    { CXCursor_VarDecl,            symbol_kind::variable_decl },
    { CXCursor_ParmDecl,           symbol_kind::parameter_decl },
    { CXCursor_TypedefDecl,        symbol_kind::typedef_decl },
    { CXCursor_MacroDefinition,    symbol_kind::macro_def },
    { CXCursor_InclusionDirective, symbol_kind::include_directive }
};

// CX_CPP_KINDS
//   constant: the symbol kinds of what only C++ declares, and of what it
// records otherwise than C does.
static const DKind CX_CPP_KINDS[] =
{
    { CXCursor_ClassDecl,                 symbol_kind::class_decl },
    { CXCursor_UnionDecl,                 symbol_kind::struct_decl },
    { CXCursor_CXXMethod,                 symbol_kind::method_decl },
    { CXCursor_ConversionFunction,        symbol_kind::method_decl },
    { CXCursor_Constructor,               symbol_kind::constructor_decl },
    { CXCursor_Destructor,                symbol_kind::destructor_decl },
    { CXCursor_Namespace,                 symbol_kind::namespace_decl },
    { CXCursor_NamespaceAlias,            symbol_kind::namespace_decl },
    { CXCursor_TypeAliasDecl,             symbol_kind::type_alias_decl },
    { CXCursor_TypeAliasTemplateDecl,     symbol_kind::type_alias_decl },
    { CXCursor_TemplateTypeParameter,     symbol_kind::template_param },
    { CXCursor_NonTypeTemplateParameter,  symbol_kind::template_param },
    { CXCursor_TemplateTemplateParameter, symbol_kind::template_param },
    { CXCursor_CXXBaseSpecifier,          symbol_kind::base_specifier },
    { CXCursor_UsingDirective,            symbol_kind::using_directive },
    { CXCursor_UsingDeclaration,          symbol_kind::using_declaration },
    { CXCursor_FriendDecl,                symbol_kind::friend_decl },
    { CXCursor_StaticAssert,              symbol_kind::static_assert_decl },
    { CX_CONCEPT_KIND,                    symbol_kind::concept_decl }
};

// CX_BODY_KINDS
//   constant: the kinds of what a function's body does.
static const DKind CX_BODY_KINDS[] =
{
    { CXCursor_CallExpr,      def_symbol_kind::call_expr },
    { CXCursor_VarDecl,       def_symbol_kind::local_var },
    { CXCursor_ReturnStmt,    def_symbol_kind::return_stmt },
    { CXCursor_MemberRef,     def_symbol_kind::member_ref },
    { CXCursor_MemberRefExpr, def_symbol_kind::member_ref },
    { CXCursor_DeclRefExpr,   def_symbol_kind::decl_ref }
};

/**
 * @brief Looks a kind of cursor up in a table.
 *
 * @param[in] _table  the table.
 * @param[in] _count  how many rows it has.
 * @param[in] _kind   the kind of cursor.
 * @return the symbol kind beside it; unknown where the table has no such row.
 */
static
re_std::uint16_t
cx_look_up(
    const DKind* _table,
    std::size_t  _count,
    int          _kind
)
{
    // no kind has two rows
    for (std::size_t at = 0u; at < _count; ++at)
    {
        // this one
        if (_table[at].m_cursor == _kind)
        {
            return _table[at].m_symbol;
        }
    }

    return symbol_kind::unknown;
}

/*
cx_symbol_kind_c
  A union has a kind of its own here, and a struct's in C++.
*/
re_std::uint16_t
cx_symbol_kind_c(
    CXCursor _cursor
)
{
    return cx_look_up(CX_C_KINDS,
                      std::size(CX_C_KINDS),
                      clang_getCursorKind(_cursor));
}

/*
cx_symbol_kind_cpp
  A template is looked up as what it makes, and a deduction guide as a function.
*/
re_std::uint16_t
cx_symbol_kind_cpp(
    CXCursor _cursor
)
{
    // which libclang calls an enumeration
    if (cx_is_using_enum(_cursor))
    {
        return symbol_kind::using_declaration;
    }

    const CXCursorKind     plain  = cx_plain_kind(_cursor);
    const int              kind   = (plain == CXCursor_UnexposedDecl)
        ? cx_unexposed_kind(_cursor)
        : static_cast<int>(plain);
    const re_std::uint16_t symbol = cx_look_up(CX_CPP_KINDS,
                                               std::size(CX_CPP_KINDS),
                                               kind);

    // what C++ shares with C is C's
    return (symbol != symbol_kind::unknown)
        ? symbol
        : cx_look_up(CX_C_KINDS,
                     std::size(CX_C_KINDS),
                     kind);
}

/*
cx_symbol_kind_body
  A structured binding's variable, and each name it binds, is a local variable.
A constructor's initializers and a designated one name members without an
expression.
*/
re_std::uint16_t
cx_symbol_kind_body(
    CXCursor _cursor
)
{
    return cx_look_up(CX_BODY_KINDS,
                      std::size(CX_BODY_KINDS),
                      cx_kind(_cursor));
}

NS_END  // parse
NS_END  // djinterp


#endif  // the floor, and D_INTERNAL_PARSE_LIBCLANG
