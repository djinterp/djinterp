/*******************************************************************************
* djinterp [parse]                                              clang_reader.cpp
*
*   clang_read, declared in clang_util.hpp: a buffer read by the compiler, and
* its cursors recorded as symbols.
*   The buffer is handed to libclang from memory, under a file's name, with the
* files that DClangOptions holds. What the compiler says of it is recorded in
* the context, and may refuse it; then its tree is walked, from the top of a
* stack of cursors still to be read, so that the depth of the code is a matter
* of memory and not of the machine's own stack. Each cursor is recorded, looked
* through or passed over. There are two such readings: declarations', where a
* symbol goes under the one it stands in, and definitions', where all that a
* function does goes in one list under the function.
*
*
* requires:  C++17 <--> C++26
* path:      /src/djinterp/modules/parse/cpp/parsers/cpp/clang_reader.cpp
* link(s):   https://clang.llvm.org/doxygen/group__CINDEX.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../../../inc/djinterp/modules/parse/cpp/parsers/cpp/clang_util.hpp"  // corresponding header

#if ( D_ENV_LANG_IS_CPP17_OR_HIGHER &&                                        \
      (D_INTERNAL_PARSE_LIBCLANG == 1) )

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector


NS_DJINTERP
NS_PARSE


//==============================================================================
// 1.  THE COMPILER'S ARGUMENTS
//==============================================================================

/**
 * @brief The compiler's arguments for a reading.
 *
 * @param[in] _options    what is asked for.
 * @param[in] _front_end  the reading.
 * @return the arguments, the user's own last, so that they have the last word.
 *
 * The compiler gives up after twenty errors unless it is told not to; that is
 * m_refuse's to decide. A header read by itself is no fault, so neither is its
 * #pragma once. And for Windows, as Microsoft's compiler once did, it puts off
 * reading a function template's body until the template is used, which here it
 * is not: the function would not be known for a definition.
 */
static
std::vector<std::string>
clang_arguments(
    const DClangOptions&  _options,
    const DClangFrontEnd& _front_end
)
{
    std::vector<std::string> arguments = {
        "-x",
        _front_end.m_language,
        "-std=" + ((_options.m_standard.empty())
                   ? std::string(_front_end.m_standard)
                   : _options.m_standard),
        "-ferror-limit=0",
        "-fno-delayed-template-parsing",
        "-Wno-pragma-once-outside-header"
    };

    // any comment documents what follows it
    if (_options.m_all_comments)
    {
        arguments.push_back("-fparse-all-comments");
    }

    arguments.insert(arguments.end(),
                     _options.m_arguments.begin(),
                     _options.m_arguments.end());

    return arguments;
}

/**
 * @brief Whether the arguments ask for C++17 or later.
 *
 * @param[in] _arguments  the arguments, in the compiler's order.
 * @return true unless the last that names a level names an older one; for C,
 *         which has none of it, true or false.
 */
static
bool
clang_is_cpp17(
    const std::vector<std::string>& _arguments
)
{
    bool newer = true;

    // the last of them holds
    for (const std::string& argument : _arguments)
    {
        const std::size_t level = argument.find("++");

        // C++98 by another name, or a level
        if (argument == "-ansi")
        {
            newer = false;
        }
        else if ( (argument.find("-std=") != std::string::npos) &&
                  (level != std::string::npos) )
        {
            const std::string year = argument.substr(level + 2u);

            newer = ( (year != "98")  &&
                      (year != "03")  &&
                      (year != "0x")  &&
                      (year != "11")  &&
                      (year != "1y")  &&
                      (year != "14") );
        }
    }

    return newer;
}

/**
 * @brief The compiler's switches for a reading.
 *
 * @param[in] _options    what is asked for.
 * @param[in] _front_end  the reading.
 * @return a set of CXTranslationUnit_Flags.
 */
static
unsigned
clang_flags(
    const DClangOptions&  _options,
    const DClangFrontEnd& _front_end
)
{
    unsigned flags = CXTranslationUnit_None;

    // the preprocessor's record is kept only for what is recorded of it
    if ( (!_front_end.m_definitions) &&
         ( (_options.m_macros) ||
           (_options.m_includes) ) )
    {
        flags |= CXTranslationUnit_DetailedPreprocessingRecord;
    }

    // definitions are of nothing without their bodies
    if ( (!_front_end.m_definitions) &&
         (_options.m_skip_bodies) )
    {
        flags |= CXTranslationUnit_SkipFunctionBodies;
    }

    // past a fatal error, where none refuses the parse; it is then an error
    if (_options.m_refuse == DClangSeverity::never)
    {
        flags |= CXTranslationUnit_KeepGoing;
    }

    return flags;
}


//==============================================================================
// 2.  THE BUFFER
//==============================================================================

// CLANG_BUFFER_MAX
//   constant: the longest buffer that is handed to the compiler, whose own
// places in a file are 31 bits.
static D_CONSTEXPR_VAR std::size_t CLANG_BUFFER_MAX = 0x7FFFFFFFu;

// DClangFiles
//   struct: the files the compiler finds in memory: their names, which the rest
// point to, and the list libclang takes.
struct DClangFiles
{
    std::vector<std::string>   m_names;
    std::vector<CXUnsavedFile> m_files;
};

/**
 * @brief Whether a path begins at a root.
 *
 * @param[in] _path  the path.
 * @return true for `/a`, `\a` and `C:\a`.
 */
static
bool
clang_is_absolute(
    const std::string& _path
)
{
    return ( (!_path.empty()) &&
             ( (_path[0] == '/')   ||
               (_path[0] == '\\')  ||
               ( (_path.size() > 1u) &&
                 (_path[1] == ':') ) ) );
}

/**
 * @brief Lists the files the compiler finds in memory.
 *
 * @param[in]  _options  what is asked for, whose files' texts are pointed to.
 * @param[in]  _name     the buffer's own name.
 * @param[in]  _text     the buffer, whose text is pointed to.
 * @param[out] _files    the list; the buffer last, before which any file of its
 *                       name gives way.
 *
 * The compiler finds a file held in memory by comparing paths as they are
 * spelled, and looks beside a file whose name has no directory under `./`. On
 * disk either spelling would do, so a relative path is listed in both.
 */
static
void
clang_list_files(
    const DClangOptions& _options,
    const std::string&   _name,
    const std::string&   _text,
    DClangFiles&         _files
)
{
    std::vector<const std::string*> texts;

    // the names first, all of them, since the list points into them
    for (const DClangFile& file : _options.m_files)
    {
        std::string name = file.m_name;

        // as it would be written without the directory it is in
        while (name.compare(0u, 2u, "./") == 0)
        {
            name.erase(0u,
                       2u);
        }

        _files.m_names.push_back(name);
        texts.push_back(&file.m_text);

        // and with it
        if (!clang_is_absolute(name))
        {
            _files.m_names.push_back("./" + name);
            texts.push_back(&file.m_text);
        }
    }

    _files.m_names.push_back(_name);
    texts.push_back(&_text);

    // then the list
    for (std::size_t at = 0u; at < texts.size(); ++at)
    {
        CXUnsavedFile file;

        file.Filename = _files.m_names[at].c_str();
        file.Contents = texts[at]->data();
        file.Length   = static_cast<unsigned long>(texts[at]->size());
        _files.m_files.push_back(file);
    }

    return;
}

/**
 * @brief The buffer's text, as the compiler is given it.
 *
 * @param[in] _state  the buffer.
 * @return all of it, with what stands before the place it is read from blanked:
 *         each line's end kept, and any other byte a space, so that what is
 *         read keeps its line, its column and its offset.
 */
static
std::string
clang_text(
    const DParseState<char>& _state
)
{
    std::string text(_state.m_data,
                     _state.m_length);

    // what is read already
    for (std::size_t at = 0u; at < _state.m_offset; ++at)
    {
        // all but the lines' ends
        if ( (text[at] != '\n') &&
             (text[at] != '\r') )
        {
            text[at] = ' ';
        }
    }

    return text;
}


//==============================================================================
// 3.  THE TRANSLATION UNIT
//==============================================================================

// DClangUnit
//   struct: a translation unit and the index it is read in, disposed of with
// its scope.
struct DClangUnit
{
    CXIndex           m_index;
    CXTranslationUnit m_unit;

    /**
     * @brief Makes an index, and no translation unit yet.
     */
    DClangUnit()
        : m_index(clang_createIndex(0,
                                    0)),
          m_unit(nullptr)
    {
    }

    /**
     * @brief Disposes of the translation unit, and then of its index.
     */
    ~DClangUnit()
    {
        // one that was made
        if (m_unit != nullptr)
        {
            clang_disposeTranslationUnit(m_unit);
        }

        clang_disposeIndex(m_index);
    }

    // each has one owner, which disposes of it
    DClangUnit(
        const DClangUnit& _other
    ) = delete;

    DClangUnit& operator=(
        const DClangUnit& _other
    ) = delete;
};

/**
 * @brief Why the compiler made no translation unit.
 *
 * @param[in] _code  what libclang's call came to.
 * @return the reason, as an error's message.
 */
static
const char*
clang_reason(
    CXErrorCode _code
)
{
    switch (_code)
    {
        case CXError_Crashed:
        {
            return "libclang crashed on the buffer";
        }

        case CXError_InvalidArguments:
        {
            return "libclang refused the call";
        }

        default:
        {
            break;
        }
    }

    return "libclang made nothing of the buffer: its arguments may name a "
           "language or a level that it does not know";
}

/**
 * @brief Has the compiler read a buffer.
 *
 * @param[in]  _arguments  its arguments.
 * @param[in]  _files      the files it finds in memory, the buffer last.
 * @param[in]  _flags      its switches.
 * @param[out] _unit       the translation unit, where it made one.
 * @return why there is none; NULL where there is.
 */
static
const char*
clang_make_unit(
    const std::vector<std::string>& _arguments,
    const DClangFiles&              _files,
    unsigned                        _flags,
    DClangUnit&                     _unit
)
{
    std::vector<const char*> arguments;

    // as libclang takes them
    for (const std::string& argument : _arguments)
    {
        arguments.push_back(argument.c_str());
    }

    std::vector<CXUnsavedFile> files = _files.m_files;
    const CXErrorCode          code  = clang_parseTranslationUnit2(
        _unit.m_index,
        _files.m_names.back().c_str(),
        arguments.data(),
        static_cast<int>(arguments.size()),
        files.data(),
        static_cast<unsigned>(files.size()),
        _flags,
        &_unit.m_unit);

    return ( (code == CXError_Success) &&
             (_unit.m_unit != nullptr) )
        ? nullptr
        : clang_reason(code);
}


//==============================================================================
// 4.  DIAGNOSTICS
//==============================================================================

// the severities are libclang's, one for one, and never is past them all
D_STATIC_ASSERT(
    ( (static_cast<int>(DClangSeverity::ignored) == CXDiagnostic_Ignored)  &&
      (static_cast<int>(DClangSeverity::note)    == CXDiagnostic_Note)     &&
      (static_cast<int>(DClangSeverity::warning) == CXDiagnostic_Warning)  &&
      (static_cast<int>(DClangSeverity::error)   == CXDiagnostic_Error)    &&
      (static_cast<int>(DClangSeverity::fatal)   == CXDiagnostic_Fatal)    &&
      (static_cast<int>(DClangSeverity::never)   >  CXDiagnostic_Fatal) ),
    "DClangSeverity: libclang's severities, in its order");

/**
 * @brief Whether a diagnostic is at least as grave as an option asks.
 *
 * @param[in] _diagnostic  the diagnostic.
 * @param[in] _least       the option.
 * @return true when it is.
 */
static
bool
clang_is_as_grave(
    CXDiagnostic   _diagnostic,
    DClangSeverity _least
)
{
    return (static_cast<int>(clang_getDiagnosticSeverity(_diagnostic)) >=
            static_cast<int>(_least));
}

/**
 * @brief A diagnostic, as an error of the parse.
 *
 * @param[in] _diagnostic  the diagnostic.
 * @param[in] _main        the buffer, as the compiler's file.
 * @param[in] _begin       where the parse began.
 * @return its severity's status; where in the buffer it points, or where the
 *         parse began for one that points into another file; and the compiler's
 *         message, which begins with the file, the line and the column.
 */
static
DParseError
clang_error(
    CXDiagnostic _diagnostic,
    CXFile       _main,
    std::size_t  _begin
)
{
    CXFile       file   = nullptr;
    unsigned     offset = 0u;
    DParseStatus status = clang_status::note;

    clang_getFileLocation(clang_getDiagnosticLocation(_diagnostic),
                          &file,
                          nullptr,
                          nullptr,
                          &offset);

    switch (clang_getDiagnosticSeverity(_diagnostic))
    {
        case CXDiagnostic_Warning:
        {
            status = clang_status::warning;

            break;
        }

        case CXDiagnostic_Error:
        {
            status = clang_status::error;

            break;
        }

        case CXDiagnostic_Fatal:
        {
            status = clang_status::fatal;

            break;
        }

        default:
        {
            break;
        }
    }

    return DParseError(
        status,
        ( (file != nullptr) &&
          (file == _main) ) ? static_cast<std::size_t>(offset)
                            : _begin,
        cx_to_string(clang_formatDiagnostic(
            _diagnostic,
            clang_defaultDiagnosticDisplayOptions())));
}

/**
 * @brief Records what the compiler said of a buffer, and finds what refuses it.
 *
 * @param[in]  _set      the diagnostics: the translation unit's, or the notes
 *                       of one of them.
 * @param[in]  _main     the buffer, as the compiler's file.
 * @param[in]  _begin    where the parse began.
 * @param[in]  _sink     where they are recorded.
 * @param[in]  _options  which are recorded, and which refuse the parse.
 * @param[out] _refusal  the first that refuses the parse; unchanged where none
 *                       does.
 * @return true when one refuses it.
 */
static
bool
clang_record_diagnostics(
    CXDiagnosticSet      _set,
    CXFile               _main,
    std::size_t          _begin,
    const DSymbolSink&   _sink,
    const DClangOptions& _options,
    DParseError&         _refusal
)
{
    // DHeldDiagnostic
    //   struct: a diagnostic, disposed of with its scope.
    struct DHeldDiagnostic
    {
        CXDiagnostic m_diagnostic;

        /**
         * @brief Disposes of the diagnostic.
         */
        ~DHeldDiagnostic()
        {
            clang_disposeDiagnostic(m_diagnostic);
        }
    };

    const unsigned count   = clang_getNumDiagnosticsInSet(_set);
    bool           refused = false;

    // in the compiler's order
    for (unsigned at = 0u; at < count; ++at)
    {
        const DHeldDiagnostic held  = { clang_getDiagnosticInSet(_set, at) };
        const DParseError     error = clang_error(held.m_diagnostic,
                                                  _main,
                                                  _begin);

        // recorded, whether or not it refuses the parse
        if (clang_is_as_grave(held.m_diagnostic,
                              _options.m_report))
        {
            _sink.record_error(error);
        }

        // the first says why
        if ( (!refused) &&
             (clang_is_as_grave(held.m_diagnostic,
                                _options.m_refuse)) )
        {
            _refusal = error;
            refused  = true;
        }

        // what it points at, which is no fault by itself
        DParseError note;

        clang_record_diagnostics(clang_getChildDiagnostics(held.m_diagnostic),
                                 _main,
                                 _begin,
                                 _sink,
                                 _options,
                                 note);
    }

    return refused;
}


//==============================================================================
// 5.  THE WALK
//==============================================================================

// DClangStep
//   struct: a cursor still to be read.
struct DClangStep
{
    CXCursor m_cursor;
    CXCursor m_parent;    // the cursor it is a child of
    DNodeId  m_node;      // the node a symbol goes under
    bool     m_function;  // whether, in the definitions' reading, a function's
                          // definition is around it
};

// DClangWalk
//   struct: a reading of a translation unit, and what is left of it.
struct DClangWalk
{
    const DSymbolSink&      m_sink;
    const DClangOptions&    m_options;
    const DClangFrontEnd&   m_front_end;
    CXFile                  m_main;   // the buffer, as the compiler's file
    bool                    m_cpp17;  // whether it is read as C++17 or later
    CXCursorSet             m_types;  // the types met so far
    std::vector<DClangStep> m_steps;  // the cursors still to be read, the next
                                      // one last

    /**
     * @brief Begins a reading, with no cursor to read yet.
     *
     * @param[in] _sink       the sink the symbols go to.
     * @param[in] _options    what is asked for.
     * @param[in] _front_end  the front end that asks.
     * @param[in] _main       the buffer, as the compiler's file.
     * @param[in] _cpp17      whether it is read as C++17 or later.
     *
     * The first three must outlive the reading, which keeps references to them.
     */
    DClangWalk(
        const DSymbolSink&    _sink,
        const DClangOptions&  _options,
        const DClangFrontEnd& _front_end,
        CXFile                _main,
        bool                  _cpp17
    )
        : m_sink(_sink),
          m_options(_options),
          m_front_end(_front_end),
          m_main(_main),
          m_cpp17(_cpp17),
          m_types(clang_createCXCursorSet()),
          m_steps()
    {
    }

    /**
     * @brief Disposes of the set of types.
     */
    ~DClangWalk()
    {
        clang_disposeCXCursorSet(m_types);
    }

    // the set has one owner, which disposes of it
    DClangWalk(
        const DClangWalk& _other
    ) = delete;

    DClangWalk& operator=(
        const DClangWalk& _other
    ) = delete;
};

/**
 * @brief Puts a cursor's children on the walk, to be read next.
 *
 * @param[in,out] _walk      the walk.
 * @param[in]     _cursor    the cursor.
 * @param[in]     _node      the node the children go under.
 * @param[in]     _function  whether a function's definition is around them.
 *
 * A body that the compiler gave a defaulted function is left out.
 */
static
void
clang_look_into(
    DClangWalk& _walk,
    CXCursor    _cursor,
    DNodeId     _node,
    bool        _function
)
{
    const std::vector<CXCursor> children = cx_children(_cursor);
    const bool                  bodiless = cx_has_no_body(_cursor);

    // the last goes on first, and so comes off last
    for (std::size_t at = children.size(); at > 0u; --at)
    {
        const DClangStep step = { children[at - 1u],
                                  _cursor,
                                  _node,
                                  _function };

        // no one wrote that one
        if ( (!bodiless) ||
             (clang_isDeclaration(clang_getCursorKind(step.m_cursor)) != 0u) )
        {
            _walk.m_steps.push_back(step);
        }
    }

    return;
}

/**
 * @brief Whether a cursor stands where symbols are recorded from.
 *
 * @param[in] _walk    the walk.
 * @param[in] _cursor  the cursor.
 * @return true for the buffer, and for the headers asked for; false for what
 *         stands in no file, as a macro that the compiler defines itself.
 *
 * What a macro makes stands where the macro is used, whichever file defines the
 * macro.
 */
static
bool
clang_is_wanted(
    const DClangWalk& _walk,
    CXCursor          _cursor
)
{
    const CXSourceLocation location = clang_getCursorLocation(_cursor);
    CXFile                 file     = nullptr;

    clang_getFileLocation(location,
                          &file,
                          nullptr,
                          nullptr,
                          nullptr);

    return ( (file != nullptr)           &&
             ( (_walk.m_options.m_included_headers) ||
               (file == _walk.m_main) )  &&
             ( (_walk.m_options.m_system_headers) ||
               (clang_Location_isInSystemHeader(location) == 0) ) );
}

/**
 * @brief Whether libclang gives a cursor a second time, or unasked.
 *
 * @param[in,out] _walk  the walk; a type met for the first time is noted.
 * @param[in]     _step  the cursor, and what is around it.
 * @return true for one to pass over.
 *
 * A type defined in a declarator, as in `struct { int x; } a, b;`, is a child
 * of each variable too. An alias's template holds the alias itself. The names
 * that a structured binding binds at namespace scope are given by themselves as
 * well as under it. An instance of a variable template or of a static member is
 * given where the template declares it.
 */
static
bool
clang_is_repeated(
    DClangWalk&       _walk,
    const DClangStep& _step
)
{
    const CXCursorKind kind   = clang_getCursorKind(_step.m_cursor);
    const CXCursorKind parent = clang_getCursorKind(_step.m_parent);

    switch (kind)
    {
        case CXCursor_StructDecl:
        case CXCursor_ClassDecl:
        case CXCursor_UnionDecl:
        case CXCursor_EnumDecl:
        {
            return (clang_CXCursorSet_insert(_walk.m_types,
                                             _step.m_cursor) == 0u);
        }

        case CXCursor_TypeAliasDecl:
        {
            return (parent == CXCursor_TypeAliasTemplateDecl);
        }

        case CXCursor_UnexposedDecl:
        {
            const std::string name =
                cx_to_string(clang_getCursorSpelling(_step.m_cursor));

            // a bound name's signature is the name alone
            return ( (cx_is_instance(_step.m_cursor)) ||
                     ( (!name.empty())                     &&
                       (parent != CXCursor_UnexposedDecl)  &&
                       (cx_signature(_step.m_cursor, false) == name) ) );
        }

        case CXCursor_VarDecl:
        case CXCursor_CXXMethod:
        {
            return cx_is_instance(_step.m_cursor);
        }

        default:
        {
            break;
        }
    }

    return false;
}

/**
 * @brief Records a cursor as a symbol.
 *
 * @param[in] _walk    the walk.
 * @param[in] _cursor  the cursor.
 * @param[in] _kind    the symbol's kind.
 * @param[in] _parent  the node it goes under.
 * @return its node.
 */
static
DNodeId
clang_record(
    const DClangWalk& _walk,
    CXCursor          _cursor,
    re_std::uint16_t  _kind,
    DNodeId           _parent
)
{
    const DSymbolSink& sink = _walk.m_sink;
    DSymbolData        data;

    data.m_kind       = _kind;
    data.m_location   = cx_source_location(_cursor,
                                           _walk.m_options.m_span,
                                           sink);
    data.m_access     = cx_access_specifier(_cursor);
    data.m_qualifiers = cx_qualifiers(_cursor,
                                      _walk.m_cpp17);
    data.m_target     = cx_target_id(_cursor);
    data.m_name_id    = sink.intern(cx_cursor_spelling(_cursor));
    data.m_type_id    = sink.intern(cx_type_spelling(_cursor));
    data.m_comment_id = sink.intern(cx_raw_comment(_cursor));

    data.set_definition(cx_is_definition(_cursor));

    // the longest of its texts, where it is asked for
    if (_walk.m_options.m_signatures)
    {
        data.m_signature_id = sink.intern(
            cx_signature(_cursor,
                         _walk.m_options.m_initializers));
    }

    // the front end's last look
    if (_walk.m_front_end.m_enrich != nullptr)
    {
        _walk.m_front_end.m_enrich(_cursor,
                                   data,
                                   sink,
                                   _walk.m_front_end.m_user);
    }

    return sink.emit(cx_stable_id(_cursor),
                     data,
                     _parent);
}

/**
 * @brief Whether what stands in a cursor that is no symbol may be one.
 *
 * @param[in] _walk    the walk.
 * @param[in] _cursor  the cursor.
 * @return true for a declaration, as a linkage block, or a scope that a front
 *         end does not record, and for a statement, where bodies are asked for;
 *         false for an expression, a reference and an attribute.
 */
static
bool
clang_is_looked_through(
    const DClangWalk& _walk,
    CXCursor          _cursor
)
{
    const CXCursorKind kind = clang_getCursorKind(_cursor);

    return ( (clang_isDeclaration(kind) != 0u) ||
             ( (_walk.m_options.m_bodies) &&
               (clang_isStatement(kind) != 0u) ) );
}

/**
 * @brief Whether a cursor is a function's own parameter.
 *
 * @param[in] _step  the cursor, and what is around it.
 * @return true for a parameter of the function it is a child of; false for a
 *         parameter in the type of a pointer to one, or a lambda's.
 */
static
bool
clang_is_own_parameter(
    const DClangStep& _step
)
{
    return ( (clang_getCursorKind(_step.m_cursor) == CXCursor_ParmDecl) &&
             (clang_equalCursors(clang_getCursorSemanticParent(_step.m_cursor),
                                 _step.m_parent) != 0u) );
}

/**
 * @brief Reads one cursor of the declarations' reading.
 *
 * @param[in,out] _walk  the walk.
 * @param[in]     _step  the cursor, and what is around it.
 */
static
void
clang_read_declaration(
    DClangWalk&       _walk,
    const DClangStep& _step
)
{
    const CXCursor     cursor = _step.m_cursor;
    const CXCursorKind kind   = clang_getCursorKind(cursor);

    // what the options leave out; what is given again; and what is a parameter
    // of a type and not of a function
    if ( ( (kind == CXCursor_MacroDefinition) &&
           (!_walk.m_options.m_macros) )       ||
         ( (kind == CXCursor_InclusionDirective) &&
           (!_walk.m_options.m_includes) )     ||
         ( (kind == CXCursor_ParmDecl) &&
           (!clang_is_own_parameter(_step)) )  ||
         (clang_is_repeated(_walk, _step)) )
    {
        return;
    }

    const re_std::uint16_t symbol = _walk.m_front_end.m_kind(cursor);

    // a symbol, whose children go under it
    if (symbol != symbol_kind::unknown)
    {
        const DNodeId node = clang_record(_walk,
                                          cursor,
                                          symbol,
                                          _step.m_node);

        clang_look_into(_walk,
                        cursor,
                        node,
                        false);
    }
    else if (clang_is_looked_through(_walk, cursor))
    {
        clang_look_into(_walk,
                        cursor,
                        _step.m_node,
                        false);
    }

    return;
}

/**
 * @brief Whether a cursor defines a function.
 *
 * @param[in] _cursor  the cursor.
 * @return true for the definition of a function, free or a member, or of a
 *         template of either.
 */
static
bool
clang_is_function_definition(
    CXCursor _cursor
)
{
    switch (clang_getCursorKind(_cursor))
    {
        case CXCursor_FunctionDecl:
        case CXCursor_CXXMethod:
        case CXCursor_Constructor:
        case CXCursor_Destructor:
        case CXCursor_ConversionFunction:
        case CXCursor_FunctionTemplate:
        {
            return cx_is_definition(_cursor);
        }

        default:
        {
            break;
        }
    }

    return false;
}

/**
 * @brief Reads one cursor of the definitions' reading.
 *
 * @param[in,out] _walk  the walk.
 * @param[in]     _step  the cursor, and what is around it.
 *
 * Every cursor is looked into, since a function may be defined, and a call
 * made, at any depth. A parameter's default is not: what it does, it does where
 * the function is called.
 */
static
void
clang_read_definition(
    DClangWalk&       _walk,
    const DClangStep& _step
)
{
    const CXCursor cursor = _step.m_cursor;

    // a type's second mention would define its members twice
    if (clang_is_repeated(_walk, _step))
    {
        return;
    }

    // a function, under the one whose body defines it, if one does
    if (clang_is_function_definition(cursor))
    {
        const DNodeId node = clang_record(_walk,
                                          cursor,
                                          def_symbol_kind::function_def,
                                          _step.m_node);

        clang_look_into(_walk,
                        cursor,
                        node,
                        true);

        return;
    }

    // a parameter of its own, and not of a lambda or a pointer in its body
    if ( (_step.m_function) &&
         (clang_is_own_parameter(_step)) )
    {
        clang_record(_walk,
                     cursor,
                     symbol_kind::parameter_decl,
                     _step.m_node);

        return;
    }

    // what the body does
    if (_step.m_function)
    {
        const re_std::uint16_t symbol = _walk.m_front_end.m_kind(cursor);

        // unless it is not asked for
        if (!_walk.m_options.m_bodies)
        {
            return;
        }

        // in one list, whatever holds what
        if (symbol != symbol_kind::unknown)
        {
            clang_record(_walk,
                         cursor,
                         symbol,
                         _step.m_node);
        }
    }

    clang_look_into(_walk,
                    cursor,
                    _step.m_node,
                    _step.m_function);

    return;
}


//==============================================================================
// 6.  READING
//==============================================================================

/**
 * @brief Records the translation unit itself, and all that is in it.
 *
 * @param[in,out] _walk    the walk, at its beginning.
 * @param[in]     _unit    the translation unit.
 * @param[in]     _name    the buffer's name.
 * @param[in]     _length  the buffer's length.
 * @return the translation unit's node.
 */
static
DNodeId
clang_walk(
    DClangWalk&        _walk,
    CXTranslationUnit  _unit,
    const std::string& _name,
    std::size_t        _length
)
{
    const CXCursor         root = clang_getTranslationUnitCursor(_unit);
    const re_std::uint32_t name = _walk.m_sink.intern(_name);
    DSymbolData            data;

    data.m_kind     = symbol_kind::translation_unit;
    data.m_name_id  = name;
    data.m_location = DSourceLocation(name,
                                      1u,
                                      1u,
                                      0u,
                                      static_cast<re_std::uint32_t>(_length));

    const DNodeId node = _walk.m_sink.emit(cx_stable_id(root),
                                           data,
                                           null_node);

    clang_look_into(_walk,
                    root,
                    node,
                    false);

    // each cursor may put its own children on
    while (!_walk.m_steps.empty())
    {
        const DClangStep step = _walk.m_steps.back();

        _walk.m_steps.pop_back();

        // where it stands goes for both readings
        if (!clang_is_wanted(_walk, step.m_cursor))
        {
            continue;
        }

        // the one or the other
        if (_walk.m_front_end.m_definitions)
        {
            clang_read_definition(_walk,
                                  step);
        }
        else
        {
            clang_read_declaration(_walk,
                                   step);
        }
    }

    return node;
}

/*
clang_read
  The buffer moves on only once its symbols are recorded, so that a parse that
fails, or throws, leaves it where it was.
*/
DParseResult<DNodeId>
clang_read(
    DParseState<char>&    _state,
    const DSymbolSink&    _sink,
    const DClangOptions&  _options,
    const DClangFrontEnd& _front_end
)
{
    const std::size_t length = _state.remaining();
    const std::string name   = (_options.m_filename.empty())
        ? std::string(_front_end.m_filename)
        : _options.m_filename;

    // nothing to read, or too much
    if (length == 0u)
    {
        return DParseResult<DNodeId>::make_error(DParseStatusEndOfInput,
                                                 _state.m_offset,
                                                 "the buffer is empty");
    }
    else if (_state.m_length > CLANG_BUFFER_MAX)
    {
        return DParseResult<DNodeId>::make_error(
            DParseStatusOverflow,
            _state.m_offset,
            "the buffer is longer than the compiler reads");
    }

    const std::vector<std::string> arguments = clang_arguments(_options,
                                                               _front_end);
    const std::string              text      = clang_text(_state);
    DClangFiles                    files;
    DClangUnit                     unit;

    clang_list_files(_options,
                     name,
                     text,
                     files);

    const char* const reason = clang_make_unit(arguments,
                                               files,
                                               clang_flags(_options,
                                                           _front_end),
                                               unit);

    // nothing made of it
    if (reason != nullptr)
    {
        return DParseResult<DNodeId>::make_error(clang_status::unread,
                                                 _state.m_offset,
                                                 reason);
    }

    const CXFile          main = clang_getFile(unit.m_unit,
                                               name.c_str());
    const CXDiagnosticSet said =
        clang_getDiagnosticSetFromTU(unit.m_unit);
    DParseError           refusal;

    // refused for what the compiler said of it
    if (clang_record_diagnostics(said,
                                 main,
                                 _state.m_offset,
                                 _sink,
                                 _options,
                                 refusal))
    {
        return DParseResult<DNodeId>(refusal);
    }

    DClangWalk    walk(_sink,
                       _options,
                       _front_end,
                       main,
                       clang_is_cpp17(arguments));
    const DNodeId node = clang_walk(walk,
                                    unit.m_unit,
                                    name,
                                    _state.m_length);

    _state.advance(length);
    _sink.stats().m_files_consumed += 1u;
    _sink.stats().m_bytes_consumed += length;

    return DParseResult<DNodeId>(node);
}

NS_END  // parse
NS_END  // djinterp


#endif  // the floor, and D_INTERNAL_PARSE_LIBCLANG
