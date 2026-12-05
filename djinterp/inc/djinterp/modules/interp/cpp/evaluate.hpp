/*******************************************************************************
* djinterp [cpp][interp]                                            evaluate.hpp
*
* The command language run: a script's term folded into what it comes to
* (docs/djinterp/modules/interp/cpp/DESIGN.html, sections 3.3 and 5). The
* interpreter's skeleton, its second step: sequences, pipelines, `and`, `or`, `not`, the
* comparisons and literals.
*   A value is a tagged value (decision 4): `value` here holds one of
* c/util/dvalue.h's, which a djin's call gives and takes (djin.h), and owns
* it. Its tags: nothing, a truth value, an integer, a real, text (UTF-8),
* bytes, a list and a record, whose keys keep the order they were first put
* in. A command's status goes beside its value, in an `outcome`: 0 done and
* yes, 1 done and no, 2 trouble (GRAMMAR.html, section 8).
*   What each construct of this step comes to:
*
*     a ; b    a, then b, whatever a came to; b's value and status
*     a | b    b takes a's value as its input; the first stage in trouble
*              ends the pipeline with its outcome, the stages after it not
*              run; a stage that comes to no (1) does not end it
*     cmd      the command its verb names, given its words as `argv`, the
*              verb first, and the input; a verb no command has is trouble
*     a and b  b run only where a is true; the operand that decided it
*     a or b   b run only where a is false; the operand that decided it
*     not a    the truth value opposite to a's
*     a == b   a truth value: `==`, `!=`, `<`, `<=`, `>`, `>=` and `=~`
*     literal  a NUMBER an integer, or a real with a fraction; a STRING text
*
* Truth is section 5's: a truth value as it is; zero, an empty text, bytes,
* list or record false. The value has no tag for a command's status alone,
* so a construct that comes to nothing is its status: true where it is 0.
* A predicate's status is its truth's, 0 for true and 1 for false. Two
* numbers compare numerically, and a number and a text that reads wholly as
* one; two texts by code point; `==` and `!=` anything, lists item by item
* and records whatever their keys' order, the scalars inside by the same
* rule, through d_value_equal_with; an ordering of anything else is
* trouble. `=~` matches its right operand's text, a POSIX ERE
* (c/util/dregex.h), anywhere in its left's. An operand in trouble is the
* construct's trouble.
*   The term is walked with core v2's d_parse_expr_walk, a frame for each
* node entered, as section 3.3 has it: a pipeline's stages after one in
* trouble, an `and`'s operands after a false one and an `or`'s after a true
* one are skipped by the walk, not run and ignored. A sequence, the first
* stage of a pipeline and each operand of a predicate are given the input
* the construct was given.
*
* HOW TO USE
* ----------
*   Add each command to a `commands` table, a name and a function; read a
* script (language.hpp); then evaluate it with the table and an input -
* nothing, or the text standard input gave the program.
*
* OPTIONS
* -------
*   None yet: the commands are the caller's table. The registry's djins
* resolve them in a later step (DESIGN.html, section 6).
*
* CONFIGURATION
* -------------
*   C++11, the spine's floor: below it the header is empty, as it is where
* re_std has no 64-bit integer, which the tagged value needs.
*
*
* path:      /inc/djinterp/modules/interp/cpp/evaluate.hpp
* link(s):   /docs/djinterp/modules/interp/cpp/DESIGN.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.22
*                                                            revised: 2026.12.04
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VALUES
    ------
    1.  value
2.  OUTCOMES
    --------
    1.  outcome
    2.  status constants
3.  COMMANDS
    --------
    1.  command_fn
    2.  commands
4.  EVALUATING
    ----------
    1.  evaluate
*/

#ifndef DJINTERP_INTERP_EVALUATE_HPP
#define DJINTERP_INTERP_EVALUATE_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error, as
// the spine is.
#include "../../../env/env.h"  // D_ENV_LANG_*
#include "../../../../re_std/c/cstdint/dstdint.h"  // RE_STD_HAS_INT64
#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) && (RE_STD_HAS_INT64) )

// std
#include <cstddef>     // std::size_t
#include <functional>  // std::function
#include <map>         // std::map
#include <string>      // std::string
#include <utility>     // std::pair
#include <vector>      // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp" // framework root
#include "../../../c/util/dvalue.h"   // dj_value
#include "./language.hpp"      // script
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t


NS_DJINTERP
NS_INTERP


//==============================================================================
// 1.  VALUES
//==============================================================================

// 1.1
// value
//   class: a tagged value (c/util/dvalue.h), owned: made nothing, copied
// deep, cleared when it goes. A list holds values; a record holds text
// keys, in the order they were first put, each with its value; a key put
// again keeps its place and takes the later value. A host's object, which
// the language never makes, reads as nothing. Running out of memory throws
// std::bad_alloc.
class value
{
public:
    enum kind_t
    {
        nothing = 0,
        truth   = 1,
        integer = 2,
        real    = 3,
        text    = 4,
        bytes   = 5,
        list    = 6,
        record  = 7
    };

    value();
    value(const value& _other);
    value(value&& _other) noexcept;
    value& operator=(const value& _other);
    value& operator=(value&& _other) noexcept;
    ~value();

    static value of_truth(bool _truth);
    static value of_integer(re_std::int64_t _integer);
    static value of_real(double _real);
    // UTF-8 text; text that is not UTF-8 comes in as bytes
    static value of_text(const std::string& _text);
    static value of_bytes(const std::string& _bytes);
    static value of_list(const std::vector<value>& _items);
    static value of_record(
        const std::vector<std::pair<std::string, value> >& _fields);
    // a copy of a tagged value, as a djin's call leaves it
    static value of(const struct dj_value* _value);

    kind_t                                      kind() const;
    bool                                        as_truth() const;
    re_std::int64_t                             as_integer() const;
    double                                      as_real() const;
    // a text's bytes, or bytes'
    std::string                                 as_text() const;
    // how many items a list holds, or fields a record; 0 for any other
    std::size_t                                 size() const;
    std::vector<value>                          items() const;
    std::vector<std::pair<std::string, value> > fields() const;

    // the tagged value itself, to give a djin's call (djin.h)
    const struct dj_value* get() const;
    struct dj_value*       get();

    // equal by tag and contents, a record's fields in order (d_value_equal)
    bool operator==(const value& _other) const;
    bool operator!=(const value& _other) const;

    // the value as the suites write it: nothing, true, 3, 2.5, "text",
    // bytes(3), [1, 2], {k: v}
    std::string show() const;

private:
    struct dj_value m_value;
};


//==============================================================================
// 2.  OUTCOMES
//==============================================================================

// 2.1
// outcome
//   struct: what a construct came to: its value, its status, and, for
// trouble, what went wrong, with the span of the construct it went wrong
// in when the interpreter knows it.
struct outcome
{
    value            result;
    int              status;
    std::string      message;
    re_std::uint32_t offset;
    re_std::uint32_t length;
};

// 2.2
// status constants
//   constant: a status, as GRAMMAR.html's section 8 gives it.
static const int status_yes     = 0;
static const int status_no      = 1;
static const int status_trouble = 2;


//==============================================================================
// 3.  COMMANDS
//==============================================================================

// 3.1
// command_fn
//   type: a command: its words, the verb first, and its input; what it
// came to. One that throws is trouble, its exception's words the message.
typedef std::function<outcome(const std::vector<std::string>& _argv,
                              const value&                    _input)>
    command_fn;

// 3.2
// commands
//   class: the commands a script may run, by the verb's name.
class commands
{
public:
    // adds or replaces the command of a name
    void add(const std::string& _name, command_fn _run);
    // the command of a name, or NULL
    const command_fn* find(const std::string& _name) const;

private:
    std::map<std::string, command_fn> m_table;
};


//==============================================================================
// 4.  EVALUATING
//==============================================================================

// 4.1
// evaluate
//   running: a script folded, from its root, with the commands and the
// input; a script that was not read without errors is trouble, its first
// error the message.
outcome evaluate(const script&   _script,
                 const commands& _commands,
                 const value&    _input = value());


NS_END  // interp
NS_END  // djinterp

#endif  // floor, for now, and the 64-bit integer


#endif  // DJINTERP_INTERP_EVALUATE_HPP
