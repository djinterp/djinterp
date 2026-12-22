/*******************************************************************************
* djinterp [interp]                                                 evaluate.hpp
*
* The command language run: a script's term folded into what it comes to
* (docs/djinterp/modules/interp/cpp/DESIGN.html, sections 3.3 and 5). The
* interpreter's skeleton, its third step: sequences, pipelines, `and`, `or`,
* `not`, the comparisons, literals and blocks.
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
*              verb first, its blocks where it takes them, and the input; a
*              verb no command has is trouble, and so is a block given to a
*              command that takes none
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
*   A block is not run where it is written: the command it is given to runs
* it, on an item, as often as it says - once for each item of its input
* (`where`, `each`), or once - and the block's sequence is folded as a
* script is, the item its input, with the same commands. Braces holding
* nothing come to nothing, status 0. Trouble a block came to keeps its own
* span where the command passes it on.
*
* HOW TO USE
* ----------
*   Add each command to a `commands` table, a name and a function, with
* add_blocks for one that takes blocks; read a script (language.hpp); then
* evaluate it with the table and an input - nothing, or the text standard
* input gave the program. A program that shows what each statement came to,
* as a shell shows each command's output, evaluates it with evaluate_each,
* which gives each outcome of the root's sequence in turn.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The commands are the
* caller's table. The registry's djins resolve them in a later step
* (DESIGN.html, section 6).
*
* CONFIGURATION
* -------------
*   C++11, the spine's floor: below it the header is empty, as it is where
* re_std has no 64-bit integer, which the tagged value needs.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/interp/cpp/evaluate.hpp
* link(s):   /docs/djinterp/modules/interp/cpp/DESIGN.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VALUES
    ------
    1.  Values
         1.  DValue
2.  OUTCOMES
    --------
    1.  Outcomes
         1.  DOutcome
         2.  status constants
3.  COMMANDS
    --------
    1.  Commands
         1.  DCommandFn
         2.  DBlock
         3.  DBlockCommandFn
         4.  DCommands
4.  EVALUATING
    ----------
    1.  Evaluating
         1.  evaluate
    2.  A statement at a time
         1.  DStatementFn
         2.  evaluate_each
*/

#ifndef DJINTERP_INTERP_EVALUATE_HPP
#define DJINTERP_INTERP_EVALUATE_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error, as
// the spine is.
#include "../../../env/env.h"                      // D_ENV_LANG_*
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
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../../../c/util/dvalue.h"   // dj_value
#include "./language.hpp"             // DScript
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t


NS_DJINTERP
NS_INTERP

// forward declarations
class DCommands;


//==============================================================================
// 1.  VALUES
//==============================================================================

// 1.1    Values
//------------------------------------------------------------------------------
// 1.1.1
// DValue
//   class: a tagged value (c/util/dvalue.h), owned: made nothing, copied
// deep, cleared when it goes. A list holds values; a record holds text
// keys, in the order they were first put, each with its value; a key put
// again keeps its place and takes the later value. A host's object, which
// the language never makes, reads as nothing. Running out of memory throws
// std::bad_alloc.
class DValue
{
public:
    // kind_t
    //   enum: a value's kind: the tag it holds.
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

    /**
     * @brief Makes a value of nothing.
     *
     * @note A copy is deep, a move leaves nothing behind, and the value is
     *       cleared when it goes.
     */
    DValue();

    /**
     * @brief Makes a deep copy, through d_value_copy.
     *
     * @note Running out of memory throws std::bad_alloc.
     *
     * @param[in] _other  the value copied.
     */
    DValue(
        const DValue& _other
    );

    /**
     * @brief Moves the other's value in, leaving it nothing.
     *
     * @param[in,out] _other  the value moved from.
     */
    DValue(
        DValue&& _other
    ) noexcept;

    /**
     * @brief Copies a value over this one, by copy and swap.
     *
     * @note The copy is made before this value is cleared, so a copy that runs
     *       out of memory, throwing std::bad_alloc, leaves it as it was.
     *
     * @param[in] _other  the value copied.
     * @return *this.
     */
    DValue& operator=(
        const DValue& _other
    );

    /**
     * @brief Clears this value, then moves the other's in, leaving it nothing.
     *
     * @param[in,out] _other  the value moved from.
     * @return *this.
     */
    DValue& operator=(
        DValue&& _other
    ) noexcept;

    /**
     * @brief Clears the value: whatever it holds goes with it.
     */
    ~DValue();

    /**
     * @brief Makes a truth value; d_value_set_boolean.
     *
     * @param[in] _truth  the truth.
     * @return the value.
     */
    static
    DValue of_truth(
        bool _truth
    );

    /**
     * @brief Makes an integer; d_value_set_integer.
     *
     * @param[in] _integer  the integer.
     * @return the value.
     */
    static
    DValue of_integer(
        re_std::int64_t _integer
    );

    /**
     * @brief Makes a real; d_value_set_real.
     *
     * @param[in] _real  the real.
     * @return the value.
     */
    static
    DValue of_real(
        double _real
    );

    /**
     * @brief Makes UTF-8 text; text that is not UTF-8 comes in as bytes.
     *
     * @param[in] _text  the text.
     * @return the value.
     */
    static
    DValue of_text(
        const std::string& _text
    );

    /**
     * @brief Makes bytes; d_value_set_bytes.
     *
     * @param[in] _bytes  the bytes.
     * @return the value.
     */
    static
    DValue of_bytes(
        const std::string& _bytes
    );

    /**
     * @brief Makes a list, each item copied.
     *
     * @param[in] _items  the items.
     * @return the value.
     */
    static
    DValue of_list(
        const std::vector<DValue>& _items
    );

    /**
     * @brief Makes a record, each field copied under its key.
     *
     * @note A key put again keeps its place and takes the later value.
     *
     * @param[in] _fields  the fields, in order.
     * @return the value.
     */
    static
    DValue of_record(
        const std::vector<std::pair<std::string, DValue> >& _fields
    );

    /**
     * @brief Copies a tagged value, as a djin's call leaves it.
     *
     * @param[in] _value  the tagged value; `nullptr` for nothing.
     * @return the copy.
     */
    static
    DValue of(
        const struct dj_value* _value
    );

    /**
     * @brief Says the value's kind.
     *
     * @return the tag, as a kind; a host's object reads as nothing.
     */
    kind_t kind() const;

    /**
     * @brief Reads the value as a truth.
     *
     * @return the truth, or false for any other kind.
     */
    bool as_truth() const;

    /**
     * @brief Reads the value as an integer.
     *
     * @return the integer, or 0 for any other kind.
     */
    re_std::int64_t as_integer() const;

    /**
     * @brief Reads the value as a real.
     *
     * @return the real, or 0 for any other kind.
     */
    double as_real() const;

    /**
     * @brief Reads a text's bytes, or bytes'.
     *
     * @return the bytes; empty for any other kind.
     */
    std::string as_text() const;

    /**
     * @brief Says how many items a list holds, or fields a record.
     *
     * @return how many; 0 for any other kind.
     */
    std::size_t size() const;

    /**
     * @brief Copies a list's items.
     *
     * @return the items; none for any other kind.
     */
    std::vector<DValue> items() const;

    /**
     * @brief Copies a record's fields, in the order their keys were first put.
     *
     * @return the fields; none for any other kind.
     */
    std::vector<std::pair<std::string, DValue> > fields() const;

    /**
     * @brief The tagged value itself, to give a djin's call (djin.h).
     *
     * @return the tagged value.
     */
    const struct dj_value* get() const;

    /**
     * @brief The tagged value itself, to give a djin's call (djin.h).
     *
     * @return the tagged value.
     */
    struct dj_value* get();

    /**
     * @brief Says whether two values are equal, by tag and contents, a record's
     *        fields in order; d_value_equal.
     *
     * @param[in] _other  the other value.
     * @return whether they are.
     */
    bool operator==(
        const DValue& _other
    ) const;

    /**
     * @brief Says whether two values differ: not operator==.
     *
     * @param[in] _other  the other value.
     * @return whether they do.
     */
    bool operator!=(
        const DValue& _other
    ) const;

    /**
     * @brief Writes the value as the suites write it: nothing, true, 3, 2.5,
     *        "text", bytes(3), [1, 2], {k: v}.
     *
     * @return the text: an integer in decimal, a real in 17 significant digits,
     *         text quoted, bytes by their count, and lists and records their
     *         parts' shows in brackets and braces.
     */
    std::string show() const;

private:
    struct dj_value m_value;
};


//==============================================================================
// 2.  OUTCOMES
//==============================================================================

// 2.1    Outcomes
//------------------------------------------------------------------------------
// 2.1.1
// DOutcome
//   struct: what a construct came to: its value, its status, and, for
// trouble, what went wrong, with the span of the construct it went wrong
// in when the interpreter knows it.
struct DOutcome
{
    DValue           result;
    int              status;
    std::string      message;
    re_std::uint32_t offset;
    re_std::uint32_t length;
};

// 2.1.2
// status constants
//   constant: a status, as GRAMMAR.html's section 8 gives it.
static const int STATUS_YES     = 0;
static const int STATUS_NO      = 1;
static const int STATUS_TROUBLE = 2;


//==============================================================================
// 3.  COMMANDS
//==============================================================================

// 3.1    Commands
//------------------------------------------------------------------------------
// 3.1.1
// DCommandFn
//   type: a command: its words, the verb first, and its input; what it
// came to. One that throws is trouble, its exception's words the message.
typedef std::function<DOutcome(const std::vector<std::string>& _argv,
                               const DValue&                   _input)>
    DCommandFn;

// 3.1.2
// DBlock
//   class: a block a command was given: the sequence between its braces,
// which the command runs on an item as the script runs, with the script's
// commands, and where it stood among the command's words; or a raw block,
// whose text is the command's to read. It holds the
// commands by address: it is good while the command it was given to runs.
class DBlock
{
public:
    /**
     * @brief Makes the block of a script's `block` node, or of its raw
     *        block's leaf.
     *
     * @param[in] _script    the script; copied, which shares its term.
     * @param[in] _commands  the commands its sequence may run, held by
     *                       address.
     * @param[in] _node      the `block` node, or the raw block's leaf.
     * @param[in] _argument  how many of the command's words came before it,
     *                       the verb not counted.
     */
    DBlock(
        const DScript&   _script,
        const DCommands& _commands,
        re_std::uint32_t _node,
        std::size_t      _argument = 0u
    );

    /**
     * @brief Says whether the braces hold nothing.
     *
     * @return whether they do; for a raw block, whether its text is empty.
     */
    bool empty() const;

    /**
     * @brief Says whether the block is raw: text in its command's dialect,
     *        which the interpreter does not run.
     *
     * @return whether it is.
     */
    bool raw() const;

    /**
     * @brief Says how many of the command's words came before the block, the
     *        verb not counted: where it stood among the command's operands.
     *
     * @return how many.
     */
    std::size_t argument() const;

    /**
     * @brief Copies the block's text: what its braces hold, as written.
     *
     * @return the text, between the braces.
     */
    std::string text() const;

    /**
     * @brief Says where the block's text starts in the script's text.
     *
     * @return the offset of the byte after the opening brace.
     */
    re_std::uint32_t offset() const;

    /**
     * @brief Runs the block's sequence on an item.
     *
     * @param[in] _item  the value the sequence is given as its input.
     * @return what the sequence came to, as evaluate's; nothing, status 0, for
     *         braces holding nothing; trouble, at the block's span, for a raw
     *         block.
     */
    DOutcome run(
        const DValue& _item
    ) const;

private:
    DScript          m_script;
    const DCommands* m_commands;
    re_std::uint32_t m_node;
    std::size_t      m_argument;
};

// 3.1.3
// DBlockCommandFn
//   type: a command that takes blocks: its words, the verb first; its
// blocks, in the order written; and its input; what it came to. One that
// throws is trouble, its exception's words the message.
typedef std::function<DOutcome(const std::vector<std::string>& _argv,
                               const std::vector<DBlock>&      _blocks,
                               const DValue&                   _input)>
    DBlockCommandFn;

// 3.1.4
// DCommands
//   class: the commands a script may run, by the verb's name; a name names
// one command, which takes blocks or does not.
class DCommands
{
public:
    /**
     * @brief Adds the command of a name, or replaces it.
     *
     * @param[in] _name  the name.
     * @param[in] _run   the command; one of the name that takes blocks goes.
     */
    void add(
        const std::string& _name,
        DCommandFn         _run
    );

    /**
     * @brief Adds the command of a name that takes blocks, or replaces it.
     *
     * @param[in] _name  the name.
     * @param[in] _run   the command; one of the name that takes none goes.
     */
    void add_blocks(
        const std::string& _name,
        DBlockCommandFn    _run
    );

    /**
     * @brief Finds the command of a name.
     *
     * @param[in] _name  the name.
     * @return the command; NULL for a name not put, or put with an empty
     *         function.
     */
    const DCommandFn* find(
        const std::string& _name
    ) const;

    /**
     * @brief Finds the command of a name that takes blocks.
     *
     * @param[in] _name  the name.
     * @return the command; NULL for a name not put with add_blocks, or put
     *         with an empty function.
     */
    const DBlockCommandFn* find_blocks(
        const std::string& _name
    ) const;

private:
    std::map<std::string, DCommandFn>      m_table;
    std::map<std::string, DBlockCommandFn> m_blocks;
};


//==============================================================================
// 4.  EVALUATING
//==============================================================================

// 4.1    Evaluating
//------------------------------------------------------------------------------
// 4.1.1
// evaluate
/**
 * @brief Folds a script, from its root, with the commands and the input.
 *
 * @param[in] _script    the script.
 * @param[in] _commands  the commands it may run.
 * @param[in] _input     the value the script runs on.
 * @return what the script came to; a script that was not read without errors is
 *         trouble, its first error the message.
 */
DOutcome
evaluate(
    const DScript&   _script,
    const DCommands& _commands,
    const DValue&    _input = DValue()
);

// 4.2    A statement at a time
//------------------------------------------------------------------------------
// 4.2.1
// DStatementFn
//   type: what is given each statement's outcome, in turn; whether to go on.
typedef std::function<bool(const DOutcome& _outcome)> DStatementFn;

// 4.2.2
// evaluate_each
/**
 * @brief Folds a script a statement at a time: each child of its root's
 *        sequence in turn, or its root where it is one statement, each given
 *        the input, as a sequence gives it; and gives each one's outcome to
 *        `_each` as it comes.
 *
 * @param[in] _script    the script.
 * @param[in] _commands  the commands it may run.
 * @param[in] _each      given each statement's outcome; returns whether to go
 *                       on to the next.
 * @param[in] _input     the value each statement runs on.
 * @return the last outcome given, which is what evaluate gives for the same
 *         script where `_each` goes on; a script that was not read without
 *         errors is trouble, as evaluate says, and given to nothing; a text
 *         of no token - blanks and comments alone, which the reader refuses
 *         - is no statement, and comes to nothing, status 0.
 */
DOutcome
evaluate_each(
    const DScript&      _script,
    const DCommands&    _commands,
    const DStatementFn& _each,
    const DValue&       _input = DValue()
);

NS_END  // interp
NS_END  // djinterp

#endif  // floor, for now, and the 64-bit integer


#endif  // DJINTERP_INTERP_EVALUATE_HPP
