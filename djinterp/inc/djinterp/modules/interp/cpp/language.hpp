/*******************************************************************************
* djinterp [interp]                                                 language.hpp
*
* The command language read: a line or a command line into tokens, and the
* tokens into a term, on expression core v2's C API (docs/djinterp/interp/
* DESIGN.html, section 3). The interpreter's skeleton, its third step:
* sequences, pipelines, `and`, `or`, `not`, the comparisons, literals and
* blocks.
*   A line is lexed as the grammar's section I has it, with sh's quoting: a
* word is a run of bare, single-quoted and double-quoted parts, `\"` and
* `\\` escaped in double quotes; `#` begins a comment where a token could;
* a newline ends a pipeline, as `;` does. A command line the shell has
* already split is a token a word, whatever its characters: only a word
* that is wholly an operator, a keyword or a number is one (decision 2). A
* word that is wholly a number is a NUMBER; on a line, one that is wholly
* one quoted part is a STRING; either, standing where a command could, is a
* literal (the grammar's note 4).
*   The grammar of this step, lowest first, as djinterp.peg's section III
* has it:
*
*     sequence   pipeline ((';' | newline) pipeline)*       10
*     pipeline   or ('|' or)*                               20
*     or         and ('or' and)*                            30
*     and        not ('and' not)*                           40
*     not        'not' not | compare                        50, prefix
*     compare    primary (COMPARE primary)?                 60, none
*     primary    WORD argument*                  - a verb and its arguments
*              | NUMBER | STRING                 - a literal
*              | '(' sequence ')'
*     argument   WORD | NUMBER | STRING | block | raw
*     block      '{' sequence? '}'
*     raw        '{' TEXT '}'                    - in the command's dialect
*
* A command takes the words and blocks after its verb until an operator, a
* keyword, a bracket or the end; each word keeps its text as written, for
* the command's own parser to read. `;` and a newline make one flattened
* `seq` node, `|` one `pipe`, `or` one `or` and `and` one `and`; `not` a
* node of one child; a comparison a node of two, which a second beside it
* refuses; the command a `cmd` node over its words' leaves and its blocks,
* in the order written, and a literal a leaf; brackets leave no node. A
* block is a `block` node over its sequence, or over nothing where its
* braces hold none (the grammar's note 9); a brace anywhere but after a
* verb is refused. A separator may end a sequence, inside a block too, and
* blank lines are passed over.
*   A raw block is a block in a dialect of its own: awk's, say. Its text is
* the command's to read, and so is its end: where the words since a
* command began name one that takes a raw block, as the caller's resolver
* says (DRawBlocks), the `{` after them opens one, and the command's
* `block_end` finds the brace that closes it, so that a brace in one of the
* dialect's strings closes nothing. The text between is one RAW token, a
* leaf among the command's words; the reader counts no brace inside it.
*   A text may end before what it opened is closed: a quote, a bracket, a
* block, or an operator still waiting for its operand. Such a script is
* incomplete(), so that a prompt reads another line and tries the two
* together; a script with any other error is not. A raw block the text
* ends inside is incomplete where its `block_end` says so
* (D_PARSE_DIAG_FLAG_INCOMPLETE), or says nothing.
*
* HOW TO USE
* ----------
*   Read a text with parse_script, given a resolver where a command may take a
* raw block (djins.hpp's raw_blocks makes one from a set of djins), or a
* command line with parse_script_argv; check
* the script's ok(), and its errors() where it is not; then evaluate it
* (evaluate.hpp). sexpr() writes the term as an s-expression, for tests and
* for -v. A prompt that reads an incomplete() script reads one more line,
* joins it after a newline, and reads the whole again.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The depth guard and the
* error allowance are the parse settings' in force (`parse.expr_max_depth`,
* `parse.expr_max_errors`).
*
* CONFIGURATION
* -------------
*   C++11, the spine's floor: below it the header is empty. The library is
* a preview, built and tested by its own leaf and kept out of the install.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/interp/cpp/language.hpp
* link(s):   /docs/djinterp/modules/interp/cpp/DESIGN.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.22
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VOCABULARY
    ----------
    1.  Vocabulary
         1.  DTokenClass
         2.  DOpId
         3.  DBlockEndFn
         4.  DRawBlocks
2.  RECORDS
    -------
    1.  Records
         1.  DToken
         2.  DDiagnostic
         3.  DScript
3.  READING
    -------
    1.  Reading
         1.  parse_script
         2.  parse_script_argv
         3.  is_number
*/

#ifndef DJINTERP_INTERP_LANGUAGE_HPP
#define DJINTERP_INTERP_LANGUAGE_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error, as
// the spine is.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>     // std::size_t
#include <functional>  // std::function
#include <memory>      // std::shared_ptr
#include <string>      // std::string
#include <vector>      // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


// forward declarations
struct dj_parse_diag_sink;
struct dj_parse_expr_term;
struct dj_parse_span;

NS_DJINTERP
NS_INTERP


//==============================================================================
// 1.  VOCABULARY
//==============================================================================

// 1.1    Vocabulary
//------------------------------------------------------------------------------
// 1.1.1
// DTokenClass
//   enum: the language's token classes, core v2's `cls`; 0 is the end.
enum DTokenClass
{
    token_end      = 0,
    token_word     = 1,   // a verb or an argument
    token_semi     = 2,   // ;
    token_newline  = 3,   // a newline, read as ;
    token_bar      = 4,   // |
    token_lparen   = 5,   // (
    token_rparen   = 6,   // )
    token_lbrace   = 7,   // {, a block's
    token_rbrace   = 8,   // }
    token_and      = 9,   // and, standing alone
    token_or       = 10,  // or
    token_not      = 11,  // not
    token_eq       = 12,  // ==, standing alone
    token_ne       = 13,  // !=
    token_lt       = 14,  // <
    token_le       = 15,  // <=
    token_gt       = 16,  // >
    token_ge       = 17,  // >=
    token_match    = 18,  // =~
    token_number   = 19,  // a word that is wholly a number
    token_string   = 20,  // a word that is wholly one quoted part
    token_raw      = 21   // a raw block: the text between its braces
};

// 1.1.2
// DOpId
//   enum: the term's operators, core v2's ids; 0 is none.
enum DOpId
{
    op_seq   = 1,   // ; and newline, flattened, at 10
    op_pipe  = 2,   // |, flattened, at 20
    op_cmd   = 3,   // a command: its verb and arguments, built by its role
    op_group = 4,   // ( ), transparent: it leaves no node
    op_or    = 5,   // or, flattened, at 30
    op_and   = 6,   // and, flattened, at 40
    op_not   = 7,   // not, prefix, at 50
    op_eq    = 8,   // ==, at 60, as each comparison: none beside another
    op_ne    = 9,   // !=
    op_lt    = 10,  // <
    op_le    = 11,  // <=
    op_gt    = 12,  // >
    op_ge    = 13,  // >=
    op_match = 14,  // =~
    op_block = 15   // { }, a command's block: its sequence, or nothing
};

// 1.1.3
// DBlockEndFn
//   type: where a raw block ends, as a djin command's `block_end` finds it
// (djin.h): given the bytes after the opening brace, how many, where they
// start for the sink's spans (or null), and parse's diagnostic sink (or
// null), `true` with the closing brace's offset among the bytes; or
// `false`, saying why to the sink, with D_PARSE_DIAG_FLAG_INCOMPLETE where
// the text ends inside the block.
typedef bool (*DBlockEndFn)(const char*                 _text,
                            std::size_t                 _length,
                            const struct dj_parse_span* _at,
                            struct dj_parse_diag_sink*  _diag,
                            std::size_t*                _end);

// 1.1.4
// DRawBlocks
//   type: the reader's resolver of raw blocks: given the words since a
// command began, its verb first, the function that finds where the raw
// block a `{` after them opens ends; `nullptr` where that command takes no
// raw block, so that the `{` opens a block of the language. An empty one
// makes no raw block.
typedef std::function<DBlockEndFn(const std::vector<std::string>& _words)>
    DRawBlocks;


//==============================================================================
// 2.  RECORDS
//==============================================================================

// 2.1    Records
//------------------------------------------------------------------------------
// 2.1.1
// DToken
//   struct: one token: its class, its text as the command is to see it -
// quotes taken off, escapes read - and its span in the source; whether a
// blank, or a line, came before it.
struct DToken
{
    DTokenClass      cls;
    std::string      text;
    re_std::uint32_t offset;
    re_std::uint32_t length;
    bool             space_before;
    bool             line_before;
};

// 2.1.2
// DDiagnostic
//   struct: an error found reading: its words, and its span in the source.
struct DDiagnostic
{
    std::string      message;
    re_std::uint32_t offset;
    re_std::uint32_t length;
};

// 2.1.3
// DScript
//   class: a text read: its tokens, the term core v2 made of them, and the
// errors; a script with errors has no root to evaluate. Copies share the
// term, which is never changed once read.
class DScript
{
private:
    // DHeld
    //   struct: what a script holds - its tokens, its text, its errors and
    // the term with its root - laid out where the script is defined
    // (language.cpp), so that no reader of this header depends on it.
    struct DHeld;

public:
    /**
     * @brief Makes a script read from nothing: no tokens, and no root.
     *
     * @note It holds an empty term of its own, shared by its copies.
     */
    DScript();

    /**
     * @brief Says whether the script was read without an error, and so has a
     *        root.
     *
     * @return whether it was.
     */
    bool ok() const;

    /**
     * @brief The errors, the reader's and the parser's, in the order found.
     *
     * @return the errors.
     */
    const std::vector<DDiagnostic>& errors() const;

    /**
     * @brief Says whether the text ended before what it opened was closed, so
     *        that more text could make it read.
     *
     * @return whether it did: every error is a quote, a bracket or a block
     *         left open at the end, or an operator still waiting for its
     *         operand there; `false` for a script read without an error.
     */
    bool incomplete() const;

    /**
     * @brief The tokens, the end not among them.
     *
     * @return the tokens.
     */
    const std::vector<DToken>& tokens() const;

    /**
     * @brief The text the script was read from: a line, or the words joined by
     *        a space.
     *
     * @return the text.
     */
    const std::string& text() const;

    /**
     * @brief The term.
     *
     * @return the term; NULL for a script with errors.
     */
    const struct dj_parse_expr_term* term() const;

    /**
     * @brief The term's root.
     *
     * @return the root; none for a script with errors.
     */
    re_std::uint32_t root() const;

    /**
     * @brief A leaf's word: the text of the token it was made from.
     *
     * @param[in] _node  the leaf.
     * @return the word; an empty word for a node that is no leaf of the term.
     */
    const std::string& word(
        re_std::uint32_t _node
    ) const;

    /**
     * @brief Writes the term as an s-expression: seq(pipe(cmd(ls, -l),
     *        cmd(wc)), cmd(x)), and(cmd(a), ==(cmd(b), "x"), not(2)),
     *        cmd(where, block(>(cmd(size), 100))), a STRING literal in quotes.
     *
     * @return the text, as sexpr_of writes it from the root; nothing for a
     *         script with errors.
     */
    std::string sexpr() const;

private:
    /**
     * @brief Makes a script from its tokens: the reader's last step.
     *
     * @param[in,out] _tokens  the tidied tokens, moved in.
     * @param[in,out] _text    the text, moved in.
     * @param[in,out] _errors  the reader's errors, moved in.
     * @param[in]     _open    whether each of the reader's errors is one the
     *                         text's end left open.
     * @return the script: the term the C parser makes, and its errors after the
     *         reader's, kept with the tokens and the text.
     */
    friend
    DScript
    parse_tokens(
        std::vector<DToken>&&      _tokens,
        std::string&&              _text,
        std::vector<DDiagnostic>&& _errors,
        bool                       _open
    );

    std::shared_ptr<DHeld> m_held;
};


//==============================================================================
// 3.  READING
//==============================================================================

// 3.1    Reading
//------------------------------------------------------------------------------
// 3.1.1
// parse_script
/**
 * @brief Reads a text, a line or a script of lines: lexed by the grammar's
 *        section I, then parsed.
 *
 * @param[in] _text  the text.
 * @param[in] _raw   says which commands take a raw block, and where one
 *                   ends; empty, the default, for none.
 * @return the script, with any errors; one with errors has no root.
 */
DScript
parse_script(
    const std::string& _text,
    const DRawBlocks&  _raw = DRawBlocks()
);

// 3.1.2
// parse_script_argv
/**
 * @brief Reads a command line the shell has split, each word a token.
 *
 * @param[in] _words  the words.
 * @return the script, with any errors; one with errors has no root.
 */
DScript
parse_script_argv(
    const std::vector<std::string>& _words
);

// 3.1.3
// is_number
/**
 * @brief Says whether a word is wholly a number, as the grammar's NUMBER is: an
 *        optional '-', digits, and a fraction's '.' and digits.
 *
 * @param[in] _word  the word.
 * @return whether it is; '.' takes digits only where a digit follows it.
 */
bool
is_number(
    const std::string& _word
);

/**
 * @brief Reads tokens already lexed into a script: what parse_script and
 *        parse_script_argv end with.
 *
 * @param[in] _tokens  the tokens, taken; the end not among them.
 * @param[in] _text    the text they were lexed from, taken.
 * @param[in] _errors  the reader's errors, taken.
 * @param[in] _open    whether each of the reader's errors is one the text's
 *                     end left open, which leaves the script incomplete.
 * @return the script, with the reader's errors and the parser's; one with
 *         errors has no root.
 */
DScript
parse_tokens(
    std::vector<DToken>&&      _tokens,
    std::string&&              _text,
    std::vector<DDiagnostic>&& _errors,
    bool                       _open
);

NS_END  // interp
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_INTERP_LANGUAGE_HPP
