/*******************************************************************************
* djinterp [msg]                                                      msg_code.h
*
*   The message codes' first layer (the message module's layers, ruled
* 2026.11.17): what a code is - its number, name, class, grade and template -
* the vocabulary of classes, the grades, and the levels, on the framework's
* root alone. Nothing here allocates, and nothing includes the stream, desc,
* option_env or the log, so a module below them can name its codes, their
* classes and their grades without pulling them in.
*   A code says what happened. Each module keeps a table of its codes beside
* its enum of them, a macro of rows (log.h, section 2.1): a number, a name, a
* class, a grade, a template and the facts the template names. The class says
* what kind of fault it is, from one vocabulary across modules, so a reader
* treats every module's out-of-range index alike; the grade says what the
* event did. A code's number is the value its module's enum gives it, sign and
* all; its full name is "module.name". Text may be reworded; a code's meaning
* may not.
*   The log (log.h) makes a module's rows a table it registers, writes a
* record's level from the code's grade, and writes the records.
*
* HOW TO USE
* ----------
*   Include msg_code.h to name a code's type, a class or a grade, as a caller
* holding a code does:
*     if (_code->grade >= D_MSG_GRADE_REJECTED) ...
* or a class's or grade's name, d_msg_class_name(_code->class_id). A table's
* rows name a class and a grade by what follows D_MSG_CLASS_ and D_MSG_GRADE_,
* and the log's macros complete them.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A code's meaning is
* fixed when it compiles. The log's options (log.h) choose how records are
* written.
*
* CONFIGURATION
* -------------
*   D_CFG_MSG_CLASSES_EXTRA (cfg_msg.h): a program's own classes, after the
* vocabulary.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/msg/msg_code.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  LEVELS
    ------
2.  CODES
    -----
    1.  Classes
    2.  Grades
    3.  Codes and their tables
    4.  Names
*/

#ifndef DJINTERP_C_MSG_CODE_H
#define DJINTERP_C_MSG_CODE_H 1

// std
#include <stddef.h>  // size_t, NULL
// djinterp
#include "../djinterp.h"                 // framework root
#include "../../config/c/msg/cfg_msg.h"  // D_CFG_MSG_CLASSES_EXTRA
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // int32_t, uint16_t, uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  LEVELS
//==============================================================================
//   the seven levels built in, by severity on OpenTelemetry's scale of 1 to
// 24, so a threshold is one comparison. The log adds levels of a program's
// own (log.h, section 1).

// D_MSG_LEVEL_TRACE
//   constant: severity 1: the finest: each step a program takes.
#define D_MSG_LEVEL_TRACE  1u

// D_MSG_LEVEL_DEBUG
//   constant: severity 5: what a developer reads.
#define D_MSG_LEVEL_DEBUG  5u

// D_MSG_LEVEL_INFO
//   constant: severity 9: what an operator reads: the log's threshold by
// default.
#define D_MSG_LEVEL_INFO  9u

// D_MSG_LEVEL_NOTICE
//   constant: severity 10: something normal but worth noting.
#define D_MSG_LEVEL_NOTICE  10u

// D_MSG_LEVEL_WARNING
//   constant: severity 13: something that may need a look.
#define D_MSG_LEVEL_WARNING  13u

// D_MSG_LEVEL_ERROR
//   constant: severity 17: something failed.
#define D_MSG_LEVEL_ERROR  17u

// D_MSG_LEVEL_FATAL
//   constant: severity 21: the program cannot go on.
#define D_MSG_LEVEL_FATAL  21u

// dj_msg_level
//   struct: a level: its name and its severity.
struct dj_msg_level
{
    const char* name;
    uint32_t    severity;
};


//==============================================================================
// 2.  CODES
//==============================================================================

// 2.1    Classes
//------------------------------------------------------------------------------
// D_MSG_CLASSES
//   x-macro: the vocabulary of classes, a row X(ID, "dotted.name") each, in
// order; dj_msg_class and the classes' names are made from it.
#define D_MSG_CLASSES(X)                                                       \
    X(NONE,                 "none")                                            \
    X(ACCESS_DENIED,        "access.denied")                                   \
    X(ACCESS_UNAUTHENTICATED, "access.unauthenticated")                        \
    X(ARGUMENT_NULL,        "argument.null")                                   \
    X(ARGUMENT_INVALID,     "argument.invalid")                                \
    X(ARGUMENT_UNMET,       "argument.unmet")                                  \
    X(GENERIC_CALLEE,       "generic.callee")                                  \
    X(HANDLE_RELEASED,      "handle.released")                                 \
    X(HANDLE_STALE,         "handle.stale")                                    \
    X(INTEGRITY_INVARIANT,  "integrity.invariant")                             \
    X(LIFECYCLE_UNINITIALIZED, "lifecycle.uninitialized")                      \
    X(LIFECYCLE_CLOSED,     "lifecycle.closed")                                \
    X(LIFECYCLE_FROZEN,     "lifecycle.frozen")                                \
    X(LOOKUP_NOT_FOUND,     "lookup.not_found")                                \
    X(POSITION_FROM_END,    "position.from_end")                               \
    X(POSITION_INDEX,       "position.index")                                  \
    X(POSITION_MISALIGNED,  "position.misaligned")                             \
    X(POSITION_OFFSET,      "position.offset")                                 \
    X(POSITION_RANGE,       "position.range")                                  \
    X(QUANTITY_ARITY,       "quantity.arity")                                  \
    X(QUANTITY_COUNT,       "quantity.count")                                  \
    X(QUANTITY_DEPTH,       "quantity.depth")                                  \
    X(QUANTITY_SIZE,        "quantity.size")                                   \
    X(RESOURCE_BUDGET,      "resource.budget")                                 \
    X(RESOURCE_IN_USE,      "resource.in_use")                                 \
    X(RESOURCE_MEMORY,      "resource.memory")                                 \
    X(SPAN_EMPTY,           "span.empty")                                      \
    X(SPAN_INVERTED,        "span.inverted")                                   \
    X(SPAN_OVERLAPPING,     "span.overlapping")                                \
    X(SYNC_BUSY,            "sync.busy")                                       \
    X(SYNC_WOULD_BLOCK,     "sync.would_block")                                \
    X(SYNC_DEADLOCK,        "sync.deadlock")                                   \
    X(TYPE_MISMATCH,        "type.mismatch")                                   \
    X(VALUE_NON_FINITE,     "value.non_finite")                                \
    X(VALUE_PRECISION,      "value.precision")                                 \
    X(VALUE_RANGE,          "value.range")                                     \
    X(SYNTAX_UNEXPECTED,    "syntax.unexpected")                               \
    X(SYNTAX_MISSING,       "syntax.missing")                                  \
    X(SYNTAX_UNBALANCED,    "syntax.unbalanced")                               \
    X(SYNTAX_AMBIGUOUS,     "syntax.ambiguous")                                \
    X(SYNTAX_ARITY,         "syntax.arity")                                    \
    X(CONSTRAINT_VIOLATED,  "constraint.violated")                             \
    X(OPERATION_UNSUPPORTED, "operation.unsupported")                          \
    X(IO_FAILED,            "io.failed")                                       \
    X(IO_TIMED_OUT,         "io.timed_out")                                    \
    X(IO_REFUSED,           "io.refused")                                      \
    X(IO_UNREACHABLE,       "io.unreachable")                                  \
    X(IO_RESET,             "io.reset")                                        \
    X(IO_WOULD_BLOCK,       "io.would_block")                                  \
    X(IO_INTERRUPTED,       "io.interrupted")                                  \
    X(FORMAT_MALFORMED,     "format.malformed")                                \
    X(FORMAT_UNSUPPORTED,   "format.unsupported")                              \
    X(FORMAT_TRUNCATED,     "format.truncated")                                \
    X(FORMAT_CHECKSUM,      "format.checksum")

// D_INTERNAL_MSG_CLASS_ENUM
//   macro: a class's row as its enumerator, D_MSG_CLASS_<ID>.
#define D_INTERNAL_MSG_CLASS_ENUM(id, name)  D_MSG_CLASS_##id,

// D_INTERNAL_MSG_CLASS_NAME
//   macro: a class's row as its dotted name, a row of d_msg_class_name's
// table.
#define D_INTERNAL_MSG_CLASS_NAME(id, name)  name,

// dj_msg_class
//   enum: what kind of fault a code is, from one vocabulary across modules,
// so a reader treats every module's out-of-range index alike: the
// containers' table of 11-04, the syntax family, and the classes the log's
// decisions 57, 58, 66, 78 and 81 add. Each is written by its dotted name
// (d_msg_class_name). A class is part of a code's meaning, fixed when it
// compiles and kept by the manifest; the tree's tables use only this
// vocabulary. A program's own tables may add classes of their own, by
// D_CFG_MSG_CLASSES_EXTRA (cfg_msg.h), after these.
enum dj_msg_class
{
    D_MSG_CLASSES(D_INTERNAL_MSG_CLASS_ENUM)
    D_CFG_MSG_CLASSES_EXTRA(D_INTERNAL_MSG_CLASS_ENUM)
    D_MSG_CLASS_COUNT
};

// 2.2    Grades
//------------------------------------------------------------------------------
// dj_msg_grade
//   enum: what the event did, which sets its record's level.
enum dj_msg_grade
{
    D_MSG_GRADE_OK       = 0,  // done
    D_MSG_GRADE_NOTE     = 1,  // done, and worth saying
    D_MSG_GRADE_CAVEAT   = 2,  // done, with something to know
    D_MSG_GRADE_SOFT     = 3,  // an expected miss: not found, empty
    D_MSG_GRADE_REJECTED = 4,  // refused; nothing changed
    D_MSG_GRADE_FAILED   = 5,  // tried, and could not
    D_MSG_GRADE_BROKEN   = 6,  // an invariant does not hold
    D_MSG_GRADE_COUNT    = 7
};

// 2.3    Codes and their tables
//------------------------------------------------------------------------------
//   A code's full name is "module.name"; where a build leaves out names and
// templates (the log's D_CFG_LOG_CODES 0), its name, template and facts are
// null, and it is written "module:number". A number is the value the
// module's own enum gives the code, sign and all (the log's decision 76):
// "db:-6".

// forward declarations
struct dj_msg_module;

// dj_msg_code
//   struct: one code: its table, name, template, facts, number, class and
// grade.
struct dj_msg_code
{
    const struct dj_msg_module* module;    // its table
    const char*                 name;      // "connect_timeout"; may be null
    const char*                 text;      // its template; may be null
    const char*                 facts;     // "(host, timeout_ms)"; may be
                                           // null
    int32_t                     number;    // unique in its module; may be
                                           // negative
    uint16_t                    class_id;  // enum dj_msg_class
    uint16_t                    grade;     // enum dj_msg_grade
};

// dj_msg_fact_name
//   struct: one of a module's facts and OpenTelemetry's name for it.
struct dj_msg_fact_name
{
    const char* key;   // the fact's key, as templates name it: "sqlstate"
    const char* name;  // OpenTelemetry's: "db.response.status_code"
};

// dj_msg_module
//   struct: the table a module's codes, and its facts' names, are in.
struct dj_msg_module
{
    const char*                      name;        // "net", "parse.expr"
    const struct dj_msg_code* const* codes;       // the table, in its order
    size_t                           count;
    const struct dj_msg_fact_name*   names;       // null when it names none
    size_t                           name_count;
};

// 2.4    Names
//------------------------------------------------------------------------------
/**
 * @brief A class's dotted name: "position.index".
 *
 * @param[in] _class  the class, enum dj_msg_class.
 * @return the name, static text; "?" for a class that is none.
 */
D_STATIC_INLINE const char*
d_msg_class_name(
    uint32_t _class
)
{
    static const char* const names[] =
    {
        D_MSG_CLASSES(D_INTERNAL_MSG_CLASS_NAME)
        D_CFG_MSG_CLASSES_EXTRA(D_INTERNAL_MSG_CLASS_NAME)
    };

    return (_class < (uint32_t)D_MSG_CLASS_COUNT)
               ? names[_class]
               : "?";
}

/**
 * @brief A grade's name: "rejected".
 *
 * @param[in] _grade  the grade, enum dj_msg_grade.
 * @return the name, static text; "?" for a grade that is none.
 */
D_STATIC_INLINE const char*
d_msg_grade_name(
    uint32_t _grade
)
{
    static const char* const names[] =
    {
        "ok", "note", "caveat", "soft", "rejected", "failed", "broken"
    };

    return (_grade < (uint32_t)D_MSG_GRADE_COUNT)
               ? names[_grade]
               : "?";
}

D_EXTERN_C_END


#endif  // DJINTERP_C_MSG_CODE_H
