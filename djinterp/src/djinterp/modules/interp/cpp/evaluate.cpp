/*******************************************************************************
* djinterp [cpp][interp]                                            evaluate.cpp
*
* The command language run, declared in evaluate.hpp: the value, over the
* tagged value (c/util/dvalue.h), the commands' table, what the operators
* do, and the fold, a walk of the term.
*   The walk keeps a frame for each application it is inside: the input the
* node was given, what its first child and its last came to, and whether
* the rest are to be skipped. Entering a node gives it its input from its
* parent's frame; leaving it folds what its children came to and gives that
* back. A command is run where it is entered, its words read from its
* leaves, which the walk then skips; a literal is its value.
*
*
* path:      /src/djinterp/modules/interp/cpp/evaluate.cpp
* link(s):   /docs/djinterp/modules/interp/cpp/DESIGN.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.22
*                                                            revised: 2026.12.04
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/interp/cpp/evaluate.hpp"  // corresponding header

#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) && (RE_STD_HAS_INT64) )

// std
#include <cstdio>     // std::snprintf
#include <cstdlib>    // std::strtod, std::strtoll
#include <exception>  // std::exception
#include <new>        // std::bad_alloc
#include <string>     // std::string
#include <utility>    // std::move, std::make_pair
#include <vector>     // std::vector
// djinterp
#include "../../../../../inc/djinterp/modules/parse/c/expr/expr.h"  // core v2
#include "../../../../../inc/djinterp/c/util/dregex.h"  // =~'s patterns


NS_DJINTERP
NS_INTERP


//==============================================================================
// 1.  VALUES
//==============================================================================

/*
value_must
  Throws std::bad_alloc where a call that allocates came to false.
*/
static void
value_must(
    bool _held
)
{
    if (!_held)
    {
        throw std::bad_alloc();
    }

    return;
}

value::value()
{
    d_value_init(&m_value);
}

value::value(const value& _other)
{
    d_value_init(&m_value);
    value_must(d_value_copy(&m_value, &_other.m_value));
}

value::value(value&& _other) noexcept
{
    d_value_init(&m_value);
    d_value_move(&m_value, &_other.m_value);
}

value& value::operator=(const value& _other)
{
    if (this != &_other)
    {
        value copy(_other);

        d_value_clear(&m_value);
        d_value_move(&m_value, &copy.m_value);
    }

    return *this;
}

value& value::operator=(value&& _other) noexcept
{
    if (this != &_other)
    {
        d_value_clear(&m_value);
        d_value_move(&m_value, &_other.m_value);
    }

    return *this;
}

value::~value()
{
    d_value_clear(&m_value);
}

value value::of_truth(bool _truth)
{
    value out;

    d_value_set_boolean(&out.m_value, _truth);

    return out;
}

value value::of_integer(re_std::int64_t _integer)
{
    value out;

    d_value_set_integer(&out.m_value, (int64_t)_integer);

    return out;
}

value value::of_real(double _real)
{
    value out;

    d_value_set_real(&out.m_value, _real);

    return out;
}

/*
value::of_text
  d_value_set_text refuses text that is not UTF-8, and memory it cannot
get, with the same false; a refusal that leaves the value nothing is
retried as bytes, which only memory refuses.
*/
value value::of_text(const std::string& _text)
{
    value out;

    if (!d_value_set_text(&out.m_value, _text.data(), _text.size()))
    {
        return of_bytes(_text);
    }

    return out;
}

value value::of_bytes(const std::string& _bytes)
{
    value out;

    value_must(d_value_set_bytes(&out.m_value,
                                 (const uint8_t*)_bytes.data(),
                                 _bytes.size()));

    return out;
}

value value::of_list(const std::vector<value>& _items)
{
    value out;

    value_must(d_value_set_list(&out.m_value));

    for (const value& item : _items)
    {
        struct dj_value* const slot = d_value_list_push(&out.m_value);

        value_must( (slot != nullptr) &&
                    (d_value_copy(slot, &item.m_value)) );
    }

    return out;
}

value value::of_record(
    const std::vector<std::pair<std::string, value> >& _fields
)
{
    value out;

    value_must(d_value_set_table(&out.m_value));

    for (const auto& field : _fields)
    {
        struct dj_value* const slot =
            d_value_table_insert(&out.m_value, field.first.data(),
                                 field.first.size());

        value_must( (slot != nullptr) &&
                    (d_value_copy(slot, &field.second.m_value)) );
    }

    return out;
}

value value::of(const struct dj_value* _value)
{
    value out;

    if (_value != nullptr)
    {
        value_must(d_value_copy(&out.m_value, _value));
    }

    return out;
}

value::kind_t value::kind() const
{
    switch (d_value_tag(&m_value))
    {
        case D_VALUE_BOOLEAN: return truth;
        case D_VALUE_INTEGER: return integer;
        case D_VALUE_REAL:    return real;
        case D_VALUE_TEXT:    return text;
        case D_VALUE_BYTES:   return bytes;
        case D_VALUE_LIST:    return list;
        case D_VALUE_TABLE:   return record;
        default:              return nothing;
    }
}

bool value::as_truth() const
{
    bool out = false;

    (void)d_value_get_boolean(&m_value, &out);

    return out;
}

re_std::int64_t value::as_integer() const
{
    int64_t out = 0;

    (void)d_value_get_integer(&m_value, &out);

    return (re_std::int64_t)out;
}

double value::as_real() const
{
    double out = 0.0;

    (void)d_value_get_real(&m_value, &out);

    return out;
}

std::string value::as_text() const
{
    std::size_t length = 0u;

    if (d_value_tag(&m_value) == D_VALUE_TEXT)
    {
        const char* const text = d_value_text(&m_value, &length);

        return std::string(text, length);
    }

    if (d_value_tag(&m_value) == D_VALUE_BYTES)
    {
        const uint8_t* const bytes = d_value_bytes(&m_value, &length);

        return std::string((const char*)bytes, length);
    }

    return std::string();
}

std::size_t value::size() const
{
    switch (d_value_tag(&m_value))
    {
        case D_VALUE_LIST:  return d_value_list_count(&m_value);
        case D_VALUE_TABLE: return d_value_table_count(&m_value);
        default:            return 0u;
    }
}

std::vector<value> value::items() const
{
    std::vector<value> out;

    for (std::size_t i = 0u; i < size(); ++i)
    {
        out.push_back(of(d_value_list_get(&m_value, i)));
    }

    return out;
}

std::vector<std::pair<std::string, value> > value::fields() const
{
    std::vector<std::pair<std::string, value> > out;
    std::size_t                                 cursor = 0u;
    const char*                                 key    = nullptr;
    std::size_t                                 length = 0u;
    const struct dj_value*                      field  = nullptr;

    if (d_value_tag(&m_value) != D_VALUE_TABLE)
    {
        return out;
    }

    while ( (field = d_value_table_walk(&m_value, &cursor, &key,
                                        &length)) != nullptr )
    {
        out.push_back(std::make_pair(std::string(key, length), of(field)));
    }

    return out;
}

const struct dj_value* value::get() const
{
    return &m_value;
}

struct dj_value* value::get()
{
    return &m_value;
}

bool value::operator==(const value& _other) const
{
    return d_value_equal(&m_value, &_other.m_value);
}

bool value::operator!=(const value& _other) const
{
    return !(*this == _other);
}

std::string value::show() const
{
    char        number[40];
    std::string out;

    switch (kind())
    {
        case truth:
            return (as_truth()) ? "true" : "false";
        case integer:
            (void)std::snprintf(number, sizeof(number), "%lld",
                                (long long)as_integer());
            return number;
        case real:
            (void)std::snprintf(number, sizeof(number), "%.17g", as_real());
            return number;
        case text:
            return "\"" + as_text() + "\"";
        case bytes:
            (void)std::snprintf(number, sizeof(number), "bytes(%lu)",
                                (unsigned long)as_text().size());
            return number;
        case list:
        {
            const std::vector<value> all = items();

            for (std::size_t i = 0u; i < all.size(); ++i)
            {
                out += ( (i > 0u) ? ", " : "" ) + all[i].show();
            }

            return "[" + out + "]";
        }
        case record:
        {
            const std::vector<std::pair<std::string, value> > all = fields();

            for (std::size_t i = 0u; i < all.size(); ++i)
            {
                out += ( (i > 0u) ? ", " : "" ) + all[i].first + ": " +
                       all[i].second.show();
            }

            return "{" + out + "}";
        }
        default:
            return "nothing";
    }
}


//==============================================================================
// 2.  COMMANDS
//==============================================================================

void commands::add(
    const std::string& _name,
    command_fn         _run
)
{
    m_table[_name] = std::move(_run);

    return;
}

const command_fn* commands::find(
    const std::string& _name
) const
{
    const std::map<std::string, command_fn>::const_iterator found =
        m_table.find(_name);

    return ( (found != m_table.end()) &&
             (found->second) ) ? &found->second : nullptr;
}


//==============================================================================
// 3.  WHAT THE OPERATORS DO
//==============================================================================

/*
truth_of
  What decides an `and`, an `or` and a `not` (DESIGN.html, section 5): a
truth value as it is; zero, an empty text, bytes, list or record false.
The value has no tag for a command's status alone, so a construct that
comes to nothing is its status: true where it is 0.
*/
static bool
truth_of(
    const outcome& _outcome
)
{
    const value& it = _outcome.result;

    switch (it.kind())
    {
        case value::truth:   return it.as_truth();
        case value::integer: return (it.as_integer() != 0);
        case value::real:    return (it.as_real() != 0.0);
        case value::text:
        case value::bytes:   return (!it.as_text().empty());
        case value::list:
        case value::record:  return (it.size() > 0u);
        default:             return (_outcome.status == status_yes);
    }
}

/*
decided
  A predicate's outcome: its value, and the status its truth gives, 0 yes
and 1 no.
*/
static outcome
decided(
    const value& _value,
    bool         _truth
)
{
    return outcome{ _value, (_truth) ? status_yes : status_no,
                    std::string(), 0u, 0u };
}

// number
//   struct: a value read as a number: an integer, or a real.
struct number
{
    bool            whole;
    re_std::int64_t integer;
    double          real;
};

/*
number_of
  A value as a number: an integer or a real as it is; with `_text`, a text
that reads wholly as one - an optional '-', digits, a fraction - too.
False for anything else.
*/
static bool
number_of(
    const value& _value,
    bool         _text,
    number&      _out
)
{
    if (_value.kind() == value::integer)
    {
        _out = number{ true, _value.as_integer(), 0.0 };

        return true;
    }

    if (_value.kind() == value::real)
    {
        _out = number{ false, 0, _value.as_real() };

        return true;
    }

    if ( (!_text) ||
         (_value.kind() != value::text) )
    {
        return false;
    }

    const std::string& word = _value.as_text();

    if (!is_number(word))
    {
        return false;
    }

    _out.whole   = (word.find('.') == std::string::npos);
    _out.integer = (_out.whole) ? (re_std::int64_t)std::strtoll(
                                      word.c_str(), nullptr, 10)
                                : 0;
    _out.real    = (_out.whole) ? 0.0 : std::strtod(word.c_str(), nullptr);

    return true;
}

/*
order_of
  How two numbers order: -1, 0 or 1; integers exactly, else as reals.
*/
static int
order_of(
    const number& _a,
    const number& _b
)
{
    if ( (_a.whole) && (_b.whole) )
    {
        return (_a.integer < _b.integer) ? -1 : (_a.integer > _b.integer);
    }

    const double a = (_a.whole) ? (double)_a.integer : _a.real;
    const double b = (_b.whole) ? (double)_b.integer : _b.real;

    return (a < b) ? -1 : (a > b);
}

/*
number_at
  A tagged value as a number, as number_of reads a value, for the rule
d_value_equal_with asks of each pair it does not walk itself.
*/
static bool
number_at(
    const struct dj_value* _value,
    bool                   _text,
    number&                _out
)
{
    int64_t     integer = 0;
    double      real    = 0.0;
    const char* text    = nullptr;
    std::size_t length  = 0u;

    if (d_value_get_integer(_value, &integer))
    {
        _out = number{ true, (re_std::int64_t)integer, 0.0 };

        return true;
    }

    if (d_value_get_real(_value, &real))
    {
        _out = number{ false, 0, real };

        return true;
    }

    if ( (!_text) ||
         (d_value_tag(_value) != D_VALUE_TEXT) ||
         ((text = d_value_text(_value, &length)) == nullptr) )
    {
        return false;
    }

    const std::string word(text, length);

    if (!is_number(word))
    {
        return false;
    }

    _out.whole   = (word.find('.') == std::string::npos);
    _out.integer = (_out.whole) ? (re_std::int64_t)std::strtoll(
                                      word.c_str(), nullptr, 10)
                                : 0;
    _out.real    = (_out.whole) ? 0.0 : std::strtod(word.c_str(), nullptr);

    return true;
}

/*
same_scalar
  The language's `==` for a pair d_value_equal_with does not walk: two
numbers, or a number and a text that reads as one, numerically; any other
pair as the tagged value has it, so a list and a scalar are not equal.
*/
static int
same_scalar(
    const struct dj_value* _a,
    const struct dj_value* _b,
    void*                  _context
)
{
    const bool a_number = ( (d_value_tag(_a) == D_VALUE_INTEGER) ||
                            (d_value_tag(_a) == D_VALUE_REAL) );
    const bool b_number = ( (d_value_tag(_b) == D_VALUE_INTEGER) ||
                            (d_value_tag(_b) == D_VALUE_REAL) );
    number     a;
    number     b;

    (void)_context;

    if ( (number_at(_a, b_number, a)) &&
         (number_at(_b, a_number, b)) )
    {
        return (order_of(a, b) == 0) ? 1 : 0;
    }

    return (d_value_equal(_a, _b)) ? 1 : 0;
}

/*
same_as
  `==` by the language's rule, for two values of any kind: two lists item
by item and two records by their keys, whatever their order, and each
key's value, walked by d_value_equal_with; every other pair by
same_scalar.
*/
static bool
same_as(
    const value& _a,
    const value& _b
)
{
    const int same = d_value_equal_with(_a.get(), _b.get(), same_scalar,
                                        nullptr, 0u);

    if (same < 0)
    {
        throw std::bad_alloc();
    }

    return (same == 1);
}

/*
matches
  `a =~ b`: b's text a POSIX ERE (c/util/dregex.h), true where it matches
anywhere in a's text; a number's text is its own. Trouble, with why, for
a pattern that does not compile or an operand that is no text.
*/
static outcome
matches(
    const value& _a,
    const value& _b
)
{
    const bool texts = ( ( (_a.kind() == value::text) ||
                           (_a.kind() == value::integer) ||
                           (_a.kind() == value::real) ) &&
                         (_b.kind() == value::text) );
    const std::string subject = (_a.kind() == value::text) ? _a.as_text()
                                                          : _a.show();

    if (!texts)
    {
        return outcome{ value(), status_trouble,
                        "=~ matches a text against a pattern's text, not " +
                        _a.show() + " against " + _b.show(), 0u, 0u };
    }

    enum dj_regex_status   status  = D_REGEX_OK;
    struct dj_regex* const pattern = d_regex_compile(_b.as_text().c_str(),
                                                     &status);

    if (pattern == nullptr)
    {
        return outcome{ value(), status_trouble,
                        "'" + _b.as_text() + "' is not a pattern: " +
                        d_regex_status_text(status), 0u, 0u };
    }

    const bool found = d_regex_test(pattern, subject.data(),
                                    subject.size());

    d_regex_free(pattern);

    return decided(value::of_truth(found), found);
}

/*
compared
  A comparison's outcome (DESIGN.html, section 5): two numbers, or a number
and a text that reads wholly as one, numerically; two texts by code point;
`==` and `!=` on anything by same_as; the orderings on anything else
trouble.
*/
static outcome
compared(
    re_std::uint32_t _op,
    const value&     _a,
    const value&     _b
)
{
    static const char* const SPELLED[] = { "<", "<=", ">", ">=" };
    const bool                numeric = ( (_a.kind() == value::integer) ||
                                          (_a.kind() == value::real) ||
                                          (_b.kind() == value::integer) ||
                                          (_b.kind() == value::real) );
    number                    a;
    number                    b;
    int                       order   = 0;

    if (_op == (re_std::uint32_t)op_match)
    {
        return matches(_a, _b);
    }

    if ( (_op == (re_std::uint32_t)op_eq) ||
         (_op == (re_std::uint32_t)op_ne) )
    {
        const bool same = same_as(_a, _b);
        const bool yes  = (_op == (re_std::uint32_t)op_eq) ? same : !same;

        return decided(value::of_truth(yes), yes);
    }

    if ( (numeric) &&
         (number_of(_a, true, a)) &&
         (number_of(_b, true, b)) )
    {
        order = order_of(a, b);
    }
    else if ( (_a.kind() == value::text) &&
              (_b.kind() == value::text) )
    {
        // UTF-8's bytes order as its code points do
        order = _a.as_text().compare(_b.as_text());
        order = (order < 0) ? -1 : (order > 0);
    }
    else
    {
        return outcome{ value(), status_trouble,
                        std::string("'") + SPELLED[_op - op_lt] +
                        "' does not order " + _a.show() + " and " +
                        _b.show(), 0u, 0u };
    }

    const bool yes = (_op == (re_std::uint32_t)op_lt) ? (order < 0)
                   : (_op == (re_std::uint32_t)op_le) ? (order <= 0)
                   : (_op == (re_std::uint32_t)op_gt) ? (order > 0)
                                                      : (order >= 0);

    return decided(value::of_truth(yes), yes);
}

/*
literal_of
  A literal leaf's value: a NUMBER an integer, or a real where it has a
fraction; a STRING its text, quotes taken off.
*/
static value
literal_of(
    const script&                    _script,
    re_std::uint32_t                 _node,
    const struct dj_parse_expr_node* _leaf
)
{
    const std::string& word = _script.word(_node);
    number             read;

    if ( (_leaf->op == (re_std::uint32_t)token_number) &&
         (number_of(value::of_text(word), true, read)) )
    {
        return (read.whole) ? value::of_integer(read.integer)
                            : value::of_real(read.real);
    }

    return value::of_text(word);
}


//==============================================================================
// 4.  THE FOLD
//==============================================================================

// frame
//   struct: an application the walk is inside: its node and operator; the
// input it was given; what its first child and its last came to; whether a
// child has come to anything; and whether the rest are to be skipped - a
// pipeline's after a stage in trouble, an `and`'s after a false operand,
// an `or`'s after a true one, any operator's after one in trouble.
struct frame
{
    re_std::uint32_t node;
    re_std::uint32_t op;
    value            input;
    outcome          first;
    outcome          last;
    bool             any;
    bool             broken;
};

// walk
//   struct: the fold's state: the script, the commands, the frames from the
// root in, and what the root came to.
struct walk
{
    const script*      code;
    const commands*    table;
    value              seed;
    std::vector<frame> frames;
    outcome            done;
    bool               finished;
};

/*
trouble
  An outcome of trouble: no value, status 2, its words and span.
*/
static outcome
trouble(
    const std::string&               _message,
    const struct dj_parse_expr_node* _node
)
{
    return outcome{ value(), status_trouble, _message,
                    (_node != nullptr) ? _node->offset : 0u,
                    (_node != nullptr) ? _node->length : 0u };
}

/*
run_command
  A command node: its words from its leaves, the verb first; the command the
verb names, run with them and the input; trouble for a verb no command has,
and for a command that throws.
*/
static outcome
run_command(
    const walk&      _walk,
    re_std::uint32_t _node,
    const value&     _input
)
{
    const struct dj_parse_expr_term* const term = _walk.code->term();
    const struct dj_parse_expr_node* const node =
        d_parse_expr_term_node(term, _node);
    std::vector<std::string>               argv;

    for (re_std::uint32_t i = 0u; i < node->count; ++i)
    {
        argv.push_back(_walk.code->word(d_parse_expr_term_child(term, _node,
                                                                i)));
    }

    const command_fn* const run = _walk.table->find(argv[0]);

    if (run == nullptr)
    {
        return trouble("no command is named '" + argv[0] + "'", node);
    }

    try
    {
        outcome out = (*run)(argv, _input);

        out.offset = (out.status == status_trouble) ? node->offset : 0u;
        out.length = (out.status == status_trouble) ? node->length : 0u;

        return out;
    }
    catch (const std::exception& _caught)
    {
        return trouble(argv[0] + ": " + _caught.what(), node);
    }
    catch (...)
    {
        return trouble(argv[0] + ": failed", node);
    }
}

/*
input_of
  The input a node is given by its parent's frame: a sequence's own input
to each of its children; a pipeline's to its first stage, and each stage
before's value to the next; the seed to the root.
*/
static value
input_of(
    const walk& _walk
)
{
    if (_walk.frames.empty())
    {
        return _walk.seed;
    }

    const frame& parent = _walk.frames.back();

    return ( (parent.op == (re_std::uint32_t)op_pipe) &&
             (parent.any) ) ? parent.last.result : parent.input;
}

/*
give
  An outcome given to the parent's frame, or kept as the whole's at the
root. A pipeline marks itself broken at a stage in trouble.
*/
static void
give(
    walk&          _walk,
    const outcome& _outcome
)
{
    if (_walk.frames.empty())
    {
        _walk.done     = _outcome;
        _walk.finished = true;

        return;
    }

    frame&     parent  = _walk.frames.back();
    const bool trouble = (_outcome.status == status_trouble);
    const bool logic   = ( (parent.op != (re_std::uint32_t)op_seq) &&
                           (parent.op != (re_std::uint32_t)op_pipe) );

    parent.first  = (parent.any) ? parent.first : _outcome;
    parent.last   = _outcome;
    parent.any    = true;
    parent.broken = ( (parent.broken) ||
                      ( (trouble) &&
                        ( (parent.op == (re_std::uint32_t)op_pipe) ||
                          (logic) ) ) ||
                      ( (parent.op == (re_std::uint32_t)op_and) &&
                        (!truth_of(_outcome)) ) ||
                      ( (parent.op == (re_std::uint32_t)op_or) &&
                        (truth_of(_outcome)) ) );

    return;
}

/*
folded
  What a frame's node comes to, its children done: a sequence's and a
pipeline's last child's outcome, a broken pipeline's the stage in trouble's;
an `and`'s and an `or`'s the operand that decided it, its status by its
truth; a `not`'s the opposite truth; a comparison's, its two operands'.
An operand in trouble is the whole's trouble.
*/
static outcome
folded(
    const frame& _frame
)
{
    const re_std::uint32_t op = _frame.op;

    if ( (op == (re_std::uint32_t)op_seq) ||
         (op == (re_std::uint32_t)op_pipe) ||
         (_frame.last.status == status_trouble) )
    {
        return _frame.last;
    }

    if ( (op == (re_std::uint32_t)op_and) ||
         (op == (re_std::uint32_t)op_or) )
    {
        return decided(_frame.last.result, truth_of(_frame.last));
    }

    if (op == (re_std::uint32_t)op_not)
    {
        const bool yes = !truth_of(_frame.last);

        return decided(value::of_truth(yes), yes);
    }

    return compared(op, _frame.first.result, _frame.last.result);
}

/*
enter
  A node entered: skipped where its pipeline is broken; a command run, its
leaves skipped; a sequence or a pipeline given a frame.
*/
static int
enter(
    void*                            _ctx,
    const struct dj_parse_expr_term* _term,
    re_std::uint32_t                 _node,
    re_std::uint32_t                 _parent
)
{
    walk&                                  state = *static_cast<walk*>(_ctx);
    const struct dj_parse_expr_node* const node  =
        d_parse_expr_term_node(_term, _node);

    (void)_parent;

    if ( (!state.frames.empty()) &&
         (state.frames.back().broken) )
    {
        return D_PARSE_EXPR_WALK_SKIP;
    }

    // a literal: its value, which needs no input
    if (node->kind == D_PARSE_EXPR_NODE_LEAF)
    {
        give(state, outcome{ literal_of(*state.code, _node, node), status_yes,
                             std::string(), 0u, 0u });

        return D_PARSE_EXPR_WALK_SKIP;
    }

    if ( (node->kind == D_PARSE_EXPR_NODE_APPLY) &&
         (node->op == (re_std::uint32_t)op_cmd) )
    {
        give(state, run_command(state, _node, input_of(state)));

        return D_PARSE_EXPR_WALK_SKIP;
    }

    if ( (node->kind == D_PARSE_EXPR_NODE_APPLY) &&
         ( (node->op == (re_std::uint32_t)op_seq) ||
           ( (node->op >= (re_std::uint32_t)op_pipe) &&
             (node->op <= (re_std::uint32_t)op_match) &&
             (node->op != (re_std::uint32_t)op_group) ) ) )
    {
        const outcome none{ value(), status_yes, std::string(), 0u, 0u };

        state.frames.push_back(frame{ _node, node->op, input_of(state), none,
                                      none, false, false });

        return D_PARSE_EXPR_WALK_CONTINUE;
    }

    // what this step cannot run: the whole is trouble, and the walk ends
    state.done     = trouble("this construct comes in a later step", node);
    state.finished = true;

    return D_PARSE_EXPR_WALK_STOP;
}

/*
leave
  A node left: a sequence's or a pipeline's frame taken off, what its last
child came to given to its parent - a broken pipeline's, the stage in
trouble's.
*/
static int
leave(
    void*                            _ctx,
    const struct dj_parse_expr_term* _term,
    re_std::uint32_t                 _node,
    re_std::uint32_t                 _parent
)
{
    walk& state = *static_cast<walk*>(_ctx);

    (void)_parent;

    if ( (state.frames.empty()) ||
         (state.frames.back().node != _node) )
    {
        return D_PARSE_EXPR_WALK_CONTINUE;
    }

    outcome done = folded(state.frames.back());

    // trouble the construct found itself is said at its span
    if ( (done.status == status_trouble) &&
         (done.length == 0u) )
    {
        const struct dj_parse_expr_node* const node =
            d_parse_expr_term_node(_term, _node);

        done.offset = (node != nullptr) ? node->offset : 0u;
        done.length = (node != nullptr) ? node->length : 0u;
    }

    state.frames.pop_back();
    give(state, done);

    return D_PARSE_EXPR_WALK_CONTINUE;
}

outcome evaluate(
    const script&   _script,
    const commands& _commands,
    const value&    _input
)
{
    if (!_script.ok())
    {
        const diagnostic first = (_script.errors().empty())
                                 ? diagnostic{ "nothing to run", 0u, 0u }
                                 : _script.errors().front();

        return outcome{ value(), status_trouble, first.message, first.offset,
                        first.length };
    }

    walk state{ &_script, &_commands, _input, std::vector<frame>(),
                outcome{ value(), status_yes, std::string(), 0u, 0u },
                false };

    if ( (!d_parse_expr_walk(_script.term(), _script.root(), enter, leave,
                             &state)) ||
         (!state.finished) )
    {
        return (state.finished)
               ? state.done
               : outcome{ value(), status_trouble,
                          "the script could not be walked", 0u, 0u };
    }

    return state.done;
}


NS_END  // interp
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
