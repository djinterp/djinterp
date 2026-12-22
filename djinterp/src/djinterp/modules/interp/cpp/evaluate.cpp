/*******************************************************************************
* djinterp [interp]                                                 evaluate.cpp
*
* The command language run, declared in evaluate.hpp: the value, over the
* tagged value (c/util/dvalue.h), the commands' table, what the operators
* do, and the fold, a walk of the term.
*   The walk keeps a frame for each application it is inside: the input the
* node was given, what its first child and its last came to, and whether
* the rest are to be skipped. Entering a node gives it its input from its
* parent's frame; leaving it folds what its children came to and gives that
* back. A command is run where it is entered, its words read from its
* leaves and its blocks from its `block` nodes, which the walk then skips;
* a literal is its value. A block the command runs is folded by a walk of
* its own, from its sequence, the item its seed.
*
*
* requires:  C++11 <--> C++26
* path:      /src/djinterp/modules/interp/cpp/evaluate.cpp
* link(s):   /docs/djinterp/modules/interp/cpp/DESIGN.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.22
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/interp/cpp/evaluate.hpp"  // corresponding header

#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) && (RE_STD_HAS_INT64) )

// std
#include <cstddef>    // std::size_t
#include <cstdio>     // std::snprintf
#include <cstdlib>    // std::strtod, std::strtoll
#include <exception>  // std::exception
#include <map>        // std::map
#include <new>        // std::bad_alloc
#include <string>     // std::string
#include <utility>    // std::move, std::make_pair
#include <vector>     // std::vector
// djinterp
#include "../../../../../inc/djinterp/modules/parse/c/expr/expr.h"  // core v2
#include "../../../../../inc/djinterp/c/util/dregex.h"  // =~'s patterns
// re_std
#include "../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // int64_t,
                                                              // uint8_t,
                                                              // uint32_t


NS_DJINTERP
NS_INTERP


//==============================================================================
// 1.  VALUES
//==============================================================================

/**
 * @brief Throws std::bad_alloc where a call that allocates came to false.
 *
 * @param[in] _held  what the call came to.
 * @throws std::bad_alloc  when `_held` is false: only memory refuses.
 */
static
void
value_must(
    bool _held
)
{
    // refused: only memory refuses
    if (!_held)
    {
        throw std::bad_alloc();
    }

    return;
}

/*
DValue::DValue
  d_value_init, which each of the constructors begins with.
*/
DValue::DValue()
{
    d_value_init(&m_value);
}

/*
DValue::DValue
  A deep copy, through d_value_copy; running out of memory throws
std::bad_alloc.
*/
DValue::DValue(
    const DValue& _other
)
{
    d_value_init(&m_value);
    value_must(d_value_copy(&m_value,
                            &_other.m_value));
}

/*
DValue::DValue
  d_value_init, then d_value_move from the other.
*/
DValue::DValue(
    DValue&& _other
) noexcept
{
    d_value_init(&m_value);
    d_value_move(&m_value,
                 &_other.m_value);
}

/*
DValue::operator=
  Copy and swap: the copy is made before this value is cleared, so a copy that
runs out of memory leaves it as it was.
*/
DValue& DValue::operator=(
    const DValue& _other
)
{
    // not itself
    if (this != &_other)
    {
        DValue copy(_other);

        d_value_clear(&m_value);
        d_value_move(&m_value,
                     &copy.m_value);
    }

    return *this;
}

/*
DValue::operator=
  This value cleared, then the other's moved in.
*/
DValue& DValue::operator=(
    DValue&& _other
) noexcept
{
    // not itself
    if (this != &_other)
    {
        d_value_clear(&m_value);
        d_value_move(&m_value,
                     &_other.m_value);
    }

    return *this;
}

/*
DValue::~DValue
  Whatever the value holds goes with it.
*/
DValue::~DValue()
{
    d_value_clear(&m_value);
}

/*
DValue::of_truth
  d_value_set_boolean on a new value.
*/
DValue DValue::of_truth(
    bool _truth
)
{
    DValue out;

    d_value_set_boolean(&out.m_value,
                        _truth);

    return out;
}

/*
DValue::of_integer
  d_value_set_integer on a new value.
*/
DValue DValue::of_integer(
    re_std::int64_t _integer
)
{
    DValue out;

    d_value_set_integer(&out.m_value,
                        (int64_t)_integer);

    return out;
}

/*
DValue::of_real
  d_value_set_real on a new value.
*/
DValue DValue::of_real(
    double _real
)
{
    DValue out;

    d_value_set_real(&out.m_value,
                     _real);

    return out;
}

/*
DValue::of_text
  d_value_set_text refuses text that is not UTF-8, and memory it cannot
get, with the same false; a refusal that leaves the value nothing is
retried as bytes, which only memory refuses.
*/
DValue DValue::of_text(
    const std::string& _text
)
{
    DValue out;

    // not UTF-8: as bytes
    if (!d_value_set_text(&out.m_value,
                          _text.data(),
                          _text.size()))
    {
        return of_bytes(_text);
    }

    return out;
}

/*
DValue::of_bytes
  d_value_set_bytes on a new value; only memory refuses.
*/
DValue DValue::of_bytes(
    const std::string& _bytes
)
{
    DValue out;

    value_must(d_value_set_bytes(&out.m_value,
                                 (const uint8_t*)_bytes.data(),
                                 _bytes.size()));

    return out;
}

/*
DValue::of_list
  A list, each item copied into a slot pushed for it.
*/
DValue DValue::of_list(
    const std::vector<DValue>& _items
)
{
    DValue out;

    value_must(d_value_set_list(&out.m_value));

    // each item, into its slot
    for (const DValue& item : _items)
    {
        struct dj_value* const slot = d_value_list_push(&out.m_value);

        value_must( ( (slot != nullptr) &&
                      (d_value_copy(slot,
                                    &item.m_value)) ) );
    }

    return out;
}

/*
DValue::of_record
  A record, each field copied into a slot inserted under its key; a key put
again keeps its place and takes the later value.
*/
DValue DValue::of_record(
    const std::vector<std::pair<std::string, DValue> >& _fields
)
{
    DValue out;

    value_must(d_value_set_table(&out.m_value));

    // each field, into its slot
    for (const auto& field : _fields)
    {
        struct dj_value* const slot = d_value_table_insert(&out.m_value,
                                                           field.first.data(),
                                                           field.first.size());

        value_must( ( (slot != nullptr) &&
                      (d_value_copy(slot,
                                    &field.second.m_value)) ) );
    }

    return out;
}

/*
DValue::of
  A copy of a tagged value; nothing for `nullptr`.
*/
DValue DValue::of(
    const struct dj_value* _value
)
{
    DValue out;

    // a value to copy
    if (_value != nullptr)
    {
        value_must(d_value_copy(&out.m_value,
                                _value));
    }

    return out;
}

/*
DValue::kind
  A switch over d_value_tag, its default taking every tag the kinds do not name.
*/
DValue::kind_t DValue::kind() const
{
    // each tag, as a kind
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

/*
DValue::as_truth
  d_value_get_boolean into a false, its status set aside, so that a refusal
leaves the false.
*/
bool DValue::as_truth() const
{
    bool out = false;

    (void)d_value_get_boolean(&m_value,
                              &out);

    return out;
}

/*
DValue::as_integer
  d_value_get_integer into a 0, its status set aside, so that a refusal leaves
the 0.
*/
re_std::int64_t DValue::as_integer() const
{
    int64_t out = 0;

    (void)d_value_get_integer(&m_value,
                              &out);

    return (re_std::int64_t)out;
}

/*
DValue::as_real
  d_value_get_real into a 0.0, its status set aside, so that a refusal leaves
it.
*/
double DValue::as_real() const
{
    double out = 0.0;

    (void)d_value_get_real(&m_value,
                           &out);

    return out;
}

/*
DValue::as_text
  A text's bytes, or bytes'; empty for any other kind.
*/
std::string DValue::as_text() const
{
    std::size_t length = 0u;

    // a text
    if (d_value_tag(&m_value) == D_VALUE_TEXT)
    {
        const char* const chars = d_value_text(&m_value,
                                               &length);

        return std::string(chars,
                           length);
    }

    // bytes
    if (d_value_tag(&m_value) == D_VALUE_BYTES)
    {
        const uint8_t* const octets = d_value_bytes(&m_value,
                                                    &length);

        return std::string((const char*)octets,
                           length);
    }

    return std::string();
}

/*
DValue::size
  A list's count, or a record's; 0 for any other kind.
*/
std::size_t DValue::size() const
{
    // a list or a record: its count
    switch (d_value_tag(&m_value))
    {
        case D_VALUE_LIST:  return d_value_list_count(&m_value);
        case D_VALUE_TABLE: return d_value_table_count(&m_value);
        default:            return 0u;
    }
}

/*
DValue::items
  Each item, copied.
*/
std::vector<DValue> DValue::items() const
{
    std::vector<DValue> out;

    // each item
    for (std::size_t i = 0u; i < size(); ++i)
    {
        out.push_back(of(d_value_list_get(&m_value,
                                          i)));
    }

    return out;
}

/*
DValue::fields
  Each field, copied, walked in the order its keys were first put.
*/
std::vector<std::pair<std::string, DValue> > DValue::fields() const
{
    std::vector<std::pair<std::string, DValue> > out;
    std::size_t                                  cursor = 0u;
    const char*                                  key    = nullptr;
    std::size_t                                  length = 0u;
    const struct dj_value*                       field  = nullptr;

    // not a record: no fields
    if (d_value_tag(&m_value) != D_VALUE_TABLE)
    {
        return out;
    }

    // each field, in the order its keys were first put
    while ( (field = d_value_table_walk(&m_value,
                                        &cursor,
                                        &key,
                                        &length)) != nullptr )
    {
        out.push_back(std::make_pair(std::string(key,
                                                 length),
                                     of(field)));
    }

    return out;
}

/*
DValue::get
  The member's address: the value is never copied out.
*/
const struct dj_value* DValue::get() const
{
    return &m_value;
}

/*
DValue::get
  The tagged value itself, to change.
*/
struct dj_value* DValue::get()
{
    return &m_value;
}

/*
DValue::operator==
  d_value_equal: by tag and contents, a record's fields in order.
*/
bool DValue::operator==(
    const DValue& _other
) const
{
    return d_value_equal(&m_value,
                         &_other.m_value);
}

/*
DValue::operator!=
  Not operator==.
*/
bool DValue::operator!=(
    const DValue& _other
) const
{
    return !(*this == _other);
}

/*
DValue::show
  A switch over kind(): the numbers through snprintf into a buffer, and a list
or a record through its parts' own show, a comma before each part after the
first.
*/
std::string DValue::show() const
{
    // filled before it is read
    char        number[40];
    std::string out;

    // each kind, as the suites write it
    switch (kind())
    {
        case truth:
            return (as_truth()) ? "true" : "false";
        case integer:
            (void)std::snprintf(number,
                                sizeof(number),
                                "%lld",
                                (long long)as_integer());

            return number;
        case real:
            (void)std::snprintf(number,
                                sizeof(number),
                                "%.17g",
                                as_real());

            return number;
        case text:
            return "\"" + as_text() + "\"";
        case bytes:
            (void)std::snprintf(number,
                                sizeof(number),
                                "bytes(%lu)",
                                (unsigned long)as_text().size());

            return number;
        case list:
        {
            const std::vector<DValue> all = items();

            // each item, after a comma
            for (std::size_t i = 0u; i < all.size(); ++i)
            {
                out += ( (i > 0u) ? ", " : "" ) + all[i].show();
            }

            return "[" + out + "]";
        }
        case record:
        {
            const std::vector<std::pair<std::string, DValue> > all = fields();

            // each field, after a comma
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

/*
DCommands::add
  A command under its name; a name put again takes the later command, and one
of the name that takes blocks goes.
*/
void DCommands::add(
    const std::string& _name,
    DCommandFn         _run
)
{
    m_blocks.erase(_name);
    m_table[_name] = std::move(_run);

    return;
}

/*
DCommands::add_blocks
  A command that takes blocks under its name, as add puts one that takes none;
one of the name that takes none goes.
*/
void DCommands::add_blocks(
    const std::string& _name,
    DBlockCommandFn    _run
)
{
    m_table.erase(_name);
    m_blocks[_name] = std::move(_run);

    return;
}

/*
DCommands::find
  std::map's find; an entry whose function is empty counts as none.
*/
const DCommandFn* DCommands::find(
    const std::string& _name
) const
{
    const std::map<std::string, DCommandFn>::const_iterator found =
        m_table.find(_name);

    return ( (found != m_table.end()) &&
             (found->second) ) ? &found->second : nullptr;
}

/*
DCommands::find_blocks
  As find, over the commands that take blocks.
*/
const DBlockCommandFn* DCommands::find_blocks(
    const std::string& _name
) const
{
    const std::map<std::string, DBlockCommandFn>::const_iterator found =
        m_blocks.find(_name);

    return ( (found != m_blocks.end()) &&
             (found->second) ) ? &found->second : nullptr;
}


//==============================================================================
// 3.  WHAT THE OPERATORS DO
//==============================================================================

/**
 * @brief What decides an `and`, an `or` and a `not` (DESIGN.html, section 5).
 *
 * @param[in] _outcome  what the construct came to.
 * @return `true` for a truth value that is true, and for anything but zero, an
 *         empty text, empty bytes, an empty list or an empty record.
 *
 * The value has no tag for a command's status alone, so a construct that comes
 * to nothing is its status: true where it is 0.
 */
static
bool
truth_of(
    const DOutcome& _outcome
)
{
    const DValue& it = _outcome.result;

    // each kind's truth
    switch (it.kind())
    {
        case DValue::truth:   return it.as_truth();
        case DValue::integer: return (it.as_integer() != 0);
        case DValue::real:    return (it.as_real() != 0.0);
        case DValue::text:
        case DValue::bytes:   return (!it.as_text().empty());
        case DValue::list:
        case DValue::record:  return (it.size() > 0u);
        default:             return (_outcome.status == STATUS_YES);
    }
}

/**
 * @brief Makes a predicate's outcome: its value, and the status its truth
 *        gives.
 *
 * @param[in] _value  its value.
 * @param[in] _truth  its truth.
 * @return the outcome: status 0 yes, 1 no.
 *
 * A predicate's outcome: its value, and the status its truth gives, 0 yes and 1
 * no.
 */
static
DOutcome
decided(
    const DValue& _value,
    bool          _truth
)
{
    return DOutcome{ _value, (_truth) ? STATUS_YES : STATUS_NO,
                     std::string(), 0u, 0u };
}

// DNumber
//   struct: a value read as a number: an integer, or a real.
struct DNumber
{
    bool            whole;
    re_std::int64_t integer;
    double          real;
};

/**
 * @brief Reads a value as a number.
 *
 * @param[in]  _value  the value.
 * @param[in]  _text   whether a text that reads wholly as a number counts: an
 *                     optional '-', digits, a fraction.
 * @param[out] _out    the number.
 * @return `true` for an integer or a real, and, with `_text`, such a text.
 */
static
bool
number_of(
    const DValue& _value,
    bool          _text,
    DNumber&      _out
)
{
    // an integer
    if (_value.kind() == DValue::integer)
    {
        _out = DNumber{ true, _value.as_integer(), 0.0 };

        return true;
    }

    // a real
    if (_value.kind() == DValue::real)
    {
        _out = DNumber{ false, 0, _value.as_real() };

        return true;
    }

    // not a text, or texts not counted
    if ( (!_text) ||
         (_value.kind() != DValue::text) )
    {
        return false;
    }

    const std::string& word = _value.as_text();

    // not wholly a number
    if (!is_number(word))
    {
        return false;
    }

    _out.whole   = (word.find('.') == std::string::npos);
    _out.integer = (_out.whole) ? (re_std::int64_t)std::strtoll(word.c_str(),
                                                                nullptr,
                                                                10)
                                : 0;
    _out.real    = (_out.whole) ? 0.0 : std::strtod(word.c_str(),
                                                    nullptr);

    return true;
}

/**
 * @brief How two numbers order.
 *
 * @param[in] _a  one number.
 * @param[in] _b  the other.
 * @return -1, 0 or 1 as `_a` is below, equal to or above `_b`.
 *
 * Two integers are compared exactly; anything else as reals.
 */
static
int
order_of(
    const DNumber& _a,
    const DNumber& _b
)
{
    // two integers: compared as integers
    if ( (_a.whole) &&
         (_b.whole) )
    {
        return (_a.integer < _b.integer) ? -1 : (_a.integer > _b.integer);
    }

    const double a = (_a.whole) ? (double)_a.integer : _a.real;
    const double b = (_b.whole) ? (double)_b.integer : _b.real;

    return (a < b) ? -1 : (a > b);
}

/**
 * @brief Reads a tagged value as a number, as number_of reads a value, for the
 *        rule d_value_equal_with asks of each pair it does not walk itself.
 *
 * @param[in]  _value  the tagged value.
 * @param[in]  _text   whether a text that reads wholly as a number counts.
 * @param[out] _out    the number.
 * @return `true` if it is a number.
 */
static
bool
number_at(
    const struct dj_value* _value,
    bool                   _text,
    DNumber&               _out
)
{
    int64_t     integer = 0;
    double      real    = 0.0;
    const char* text    = nullptr;
    std::size_t length  = 0u;

    // an integer
    if (d_value_get_integer(_value,
                            &integer))
    {
        _out = DNumber{ true, (re_std::int64_t)integer, 0.0 };

        return true;
    }

    // a real
    if (d_value_get_real(_value,
                         &real))
    {
        _out = DNumber{ false, 0, real };

        return true;
    }

    // not a text, or texts not counted
    if ( (!_text)                               ||
         (d_value_tag(_value) != D_VALUE_TEXT)  ||
         ((text = d_value_text(_value,
                               &length)) == nullptr) )
    {
        return false;
    }

    const std::string word(text,
                           length);

    // not wholly a number
    if (!is_number(word))
    {
        return false;
    }

    _out.whole   = (word.find('.') == std::string::npos);
    _out.integer = (_out.whole) ? (re_std::int64_t)std::strtoll(word.c_str(),
                                                                nullptr,
                                                                10)
                                : 0;
    _out.real    = (_out.whole) ? 0.0 : std::strtod(word.c_str(),
                                                    nullptr);

    return true;
}

/**
 * @brief The language's `==` for a pair d_value_equal_with does not walk.
 *
 * @param[in] _a        one value.
 * @param[in] _b        the other.
 * @param[in] _context  unused.
 * @return 1 if they are equal, 0 if not.
 *
 * Two numbers, or a number and a text that reads as one, numerically; any
 * other pair as the tagged value has it, so a list and a scalar are not
 * equal.
 */
static
int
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
    DNumber    a        = {};
    DNumber    b        = {};

    (void)_context;

    // two numbers: by their order
    if ( (number_at(_a,
                    b_number,
                    a)) &&
         (number_at(_b,
                    a_number,
                    b)) )
    {
        return (order_of(a,
                         b) == 0) ? 1 : 0;
    }

    return (d_value_equal(_a,
                          _b)) ? 1 : 0;
}

/**
 * @brief `==` by the language's rule, for two values of any kind.
 *
 * @param[in] _a  one value.
 * @param[in] _b  the other.
 * @return `true` if they are the same: two lists item by item and two records
 *         by their keys, whatever their order, and each key's value, walked by
 *         d_value_equal_with; every other pair by same_scalar.
 *
 * Running out of memory throws std::bad_alloc.
 */
static
bool
same_as(
    const DValue& _a,
    const DValue& _b
)
{
    const int same = d_value_equal_with(_a.get(),
                                        _b.get(),
                                        same_scalar,
                                        nullptr,
                                        0u);

    // the walk ran out of memory
    if (same < 0)
    {
        throw std::bad_alloc();
    }

    return (same == 1);
}

/**
 * @brief Matches `a =~ b`: b's text a POSIX ERE (c/util/dregex.h).
 *
 * @param[in] _a  the left operand.
 * @param[in] _b  the right operand.
 * @return true where it matches anywhere in a's text; trouble, with why, for a
 *         pattern that does not compile.
 *
 * `a =~ b`: b's text a POSIX ERE (c/util/dregex.h), true where it matches
 * anywhere in a's text; a number's text is its own. Trouble, with why, for a
 * pattern that does not compile or an operand that is no text.
 */
static
DOutcome
matches(
    const DValue& _a,
    const DValue& _b
)
{
    const bool        texts   = ( ( (_a.kind() == DValue::text)     ||
                                    (_a.kind() == DValue::integer)  ||
                                    (_a.kind() == DValue::real) ) &&
                                  (_b.kind() == DValue::text) );
    const std::string subject = (_a.kind() == DValue::text) ? _a.as_text()
                                                            : _a.show();

    // not two texts
    if (!texts)
    {
        return DOutcome{ DValue(), STATUS_TROUBLE,
                         "=~ matches a text against a pattern's text, not " +
                        _a.show() + " against " + _b.show(), 0u, 0u };
    }

    enum dj_regex_status   status  = D_REGEX_OK;
    struct dj_regex* const pattern = d_regex_compile(_b.as_text().c_str(),
                                                     &status);

    // not a pattern
    if (pattern == nullptr)
    {
        return DOutcome{ DValue(), STATUS_TROUBLE,
                         "'" + _b.as_text() + "' is not a pattern: " +
                        d_regex_status_text(status), 0u, 0u };
    }

    const bool found = d_regex_test(pattern,
                                    subject.data(),
                                    subject.size());

    d_regex_free(pattern);

    return decided(DValue::of_truth(found),
                   found);
}

/**
 * @brief Compares two values (DESIGN.html, section 5).
 *
 * @param[in] _op  the comparison's operator.
 * @param[in] _a   the left operand.
 * @param[in] _b   the right operand.
 * @return the outcome; trouble for an ordering on anything but numbers and
 *         texts.
 *
 * A comparison's outcome (DESIGN.html, section 5): two numbers, or a number and
 * a text that reads wholly as one, numerically; two texts by code point; `==`
 * and `!=` on anything by same_as; the orderings on anything else trouble.
 */
static
DOutcome
compared(
    re_std::uint32_t _op,
    const DValue&    _a,
    const DValue&    _b
)
{
    static const char* const SPELLED[] = { "<", "<=", ">", ">=" };
    const bool               numeric   = ( (_a.kind() == DValue::integer)  ||
                                           (_a.kind() == DValue::real)     ||
                                           (_b.kind() == DValue::integer)  ||
                                           (_b.kind() == DValue::real) );
    DNumber                  a         = {};
    DNumber                  b         = {};
    int                      order     = 0;

    // `=~`
    if (_op == (re_std::uint32_t)op_match)
    {
        return matches(_a,
                       _b);
    }

    // `==` or `!=`
    if ( (_op == (re_std::uint32_t)op_eq) ||
         (_op == (re_std::uint32_t)op_ne) )
    {
        const bool same = same_as(_a,
                                  _b);
        const bool yes  = (_op == (re_std::uint32_t)op_eq) ? same : !same;

        return decided(DValue::of_truth(yes),
                       yes);
    }

    // two numbers, or texts that read as numbers: by their order
    if ( (numeric)       &&
         (number_of(_a,
                    true,
                    a))  &&
         (number_of(_b,
                    true,
                    b)) )
    {
        order = order_of(a,
                         b);
    }
    else if ( (_a.kind() == DValue::text) &&
              (_b.kind() == DValue::text) )
    {
        // UTF-8's bytes order as its code points do
        order = _a.as_text().compare(_b.as_text());
        order = (order < 0) ? -1 : (order > 0);
    }
    else
    {
        return DOutcome{ DValue(), STATUS_TROUBLE,
                         std::string("'") + SPELLED[_op - op_lt] +
                        "' does not order " + _a.show() + " and " +
                        _b.show(), 0u, 0u };
    }

    const bool yes = (_op == (re_std::uint32_t)op_lt) ? (order < 0)
                   : (_op == (re_std::uint32_t)op_le) ? (order <= 0)
                   : (_op == (re_std::uint32_t)op_gt) ? (order > 0)
                                                      : (order >= 0);

    return decided(DValue::of_truth(yes),
                   yes);
}

/**
 * @brief Takes a literal leaf's value.
 *
 * @param[in] _script  the script.
 * @param[in] _node    the leaf's node.
 * @param[in] _leaf    the leaf.
 * @return a NUMBER an integer, or a real where it has a fraction; a STRING its
 *         text, quotes taken off.
 *
 * A literal leaf's value: a NUMBER an integer, or a real where it has a
 * fraction; a STRING its text, quotes taken off.
 */
static
DValue
literal_of(
    const DScript&                   _script,
    re_std::uint32_t                 _node,
    const struct dj_parse_expr_node* _leaf
)
{
    const std::string& word = _script.word(_node);
    DNumber            read = {};

    // a NUMBER: an integer or a real
    if ( (_leaf->op == (re_std::uint32_t)token_number) &&
         (number_of(DValue::of_text(word),
                    true,
                    read)) )
    {
        return (read.whole) ? DValue::of_integer(read.integer)
                            : DValue::of_real(read.real);
    }

    return DValue::of_text(word);
}


//==============================================================================
// 4.  THE FOLD
//==============================================================================

// DFrame
//   struct: an application the walk is inside: its node and operator; the
// input it was given; what its first child and its last came to; whether a
// child has come to anything; and whether the rest are to be skipped - a
// pipeline's after a stage in trouble, an `and`'s after a false operand,
// an `or`'s after a true one, any operator's after one in trouble.
struct DFrame
{
    re_std::uint32_t node;
    re_std::uint32_t op;
    DValue           input;
    DOutcome         first;
    DOutcome         last;
    bool             any;
    bool             broken;
};

// DWalk
//   struct: the fold's state: the script, the commands, the frames from the
// root in, and what the root came to.
struct DWalk
{
    const DScript*      code;
    const DCommands*    table;
    DValue              seed;
    std::vector<DFrame> frames;
    DOutcome            done;
    bool                finished;
};

/**
 * @brief Makes an outcome of trouble: no value, status 2, its words and span.
 *
 * @param[in] _message  its words.
 * @param[in] _node     the node whose span it takes.
 * @return the outcome.
 */
static
DOutcome
trouble(
    const std::string&               _message,
    const struct dj_parse_expr_node* _node
)
{
    return DOutcome{ DValue(), STATUS_TROUBLE, _message,
                     (_node != nullptr) ? _node->offset : 0u,
                     (_node != nullptr) ? _node->length : 0u };
}

/**
 * @brief Runs a command node.
 *
 * @param[in] _walk   the walk.
 * @param[in] _node   the node.
 * @param[in] _input  the input.
 * @return the command's outcome; trouble for a verb no command has, for a
 *         block given to a command that takes none, and for a command that
 *         throws.
 *
 * A command node: its words from its leaves, the verb first, and its blocks
 * from its `block` nodes and its raw blocks' leaves, in the order written;
 * the command the verb names, run with them and the input. Trouble the
 * command comes to is said at the command's span, but where it carries a
 * span of its own: a block's, which a command that takes blocks passes on.
 */
static
DOutcome
run_command(
    const DWalk&     _walk,
    re_std::uint32_t _node,
    const DValue&    _input
)
{
    const struct dj_parse_expr_term* const term = _walk.code->term();
    const struct dj_parse_expr_node* const node = d_parse_expr_term_node(term,
                                                                         _node);
    std::vector<std::string>               argv;
    std::vector<DBlock>                    blocks;

    // each word and each block of the command
    for (re_std::uint32_t i = 0u; i < node->count; ++i)
    {
        const re_std::uint32_t                 child =
            d_parse_expr_term_child(term,
                                    _node,
                                    i);
        const struct dj_parse_expr_node* const part  =
            d_parse_expr_term_node(term,
                                   child);

        const bool block = ( (part != nullptr)                        &&
                             (part->kind == D_PARSE_EXPR_NODE_APPLY)  &&
                             (part->op == (re_std::uint32_t)op_block) );
        const bool raw   = ( (part != nullptr)                       &&
                             (part->kind == D_PARSE_EXPR_NODE_LEAF)  &&
                             (part->op == (re_std::uint32_t)token_raw) );

        // a block, of the language or raw: kept apart from the words
        if ( (block) ||
             (raw) )
        {
            blocks.push_back(DBlock(*_walk.code,
                                    *_walk.table,
                                    child,
                                    (argv.empty()) ? 0u : (argv.size() - 1u)));

            continue;
        }

        argv.push_back(_walk.code->word(child));
    }

    const DBlockCommandFn* const run_blocks = _walk.table->find_blocks(argv[0]);
    const DCommandFn* const      run        = _walk.table->find(argv[0]);

    // no command of the verb's name
    if ( (run == nullptr) &&
         (run_blocks == nullptr) )
    {
        return trouble("no command is named '" + argv[0] + "'",
                       node);
    }

    // a block given to a command that takes none
    if ( (run_blocks == nullptr) &&
         (!blocks.empty()) )
    {
        return trouble("'" + argv[0] + "' takes no block",
                       node);
    }

    try
    {
        DOutcome out = (run_blocks != nullptr)
                       ? (*run_blocks)(argv, blocks, _input)
                       : (*run)(argv, _input);

        // trouble a block came to, passed on: its own span kept
        if ( (out.status == STATUS_TROUBLE)  &&
             (run_blocks != nullptr)         &&
             (out.length > 0u) )
        {
            return out;
        }

        out.offset = (out.status == STATUS_TROUBLE) ? node->offset : 0u;
        out.length = (out.status == STATUS_TROUBLE) ? node->length : 0u;

        return out;
    }
    catch (const std::exception& _caught)
    {
        return trouble(argv[0] + ": " + _caught.what(),
                       node);
    }
    catch (...)
    {
        return trouble(argv[0] + ": failed",
                       node);
    }
}

/**
 * @brief Says the input a node is given by its parent's frame.
 *
 * @param[in] _walk  the walk.
 * @return the input.
 *
 * The input a node is given by its parent's frame: a sequence's own input to
 * each of its children; a pipeline's to its first stage, and each stage
 * before's value to the next; the seed to the root.
 */
static
DValue
input_of(
    const DWalk& _walk
)
{
    // no frame: the seed
    if (_walk.frames.empty())
    {
        return _walk.seed;
    }

    const DFrame& parent = _walk.frames.back();

    return ( (parent.op == (re_std::uint32_t)op_pipe) &&
             (parent.any) ) ? parent.last.result : parent.input;
}

/**
 * @brief Gives an outcome to the parent's frame, or keeps it as the whole's at
 *        the root.
 *
 * @param[in,out] _walk     the walk.
 * @param[in]     _outcome  the outcome.
 *
 * An outcome given to the parent's frame, or kept as the whole's at the root. A
 * pipeline marks itself broken at a stage in trouble.
 */
static
void
give(
    DWalk&          _walk,
    const DOutcome& _outcome
)
{
    // the root: done
    if (_walk.frames.empty())
    {
        _walk.done     = _outcome;
        _walk.finished = true;

        return;
    }

    DFrame&    parent  = _walk.frames.back();
    const bool trouble = (_outcome.status == STATUS_TROUBLE);
    const bool logic   = ( (parent.op != (re_std::uint32_t)op_seq) &&
                           (parent.op != (re_std::uint32_t)op_pipe) );

    parent.first  = (parent.any) ? parent.first : _outcome;
    parent.last   = _outcome;
    parent.any    = true;
    parent.broken = ( (parent.broken)            ||
                      ( (trouble) &&
                        ( (parent.op == (re_std::uint32_t)op_pipe) ||
                          (logic) ) )            ||
                      ( (parent.op == (re_std::uint32_t)op_and) &&
                        (!truth_of(_outcome)) )  ||
                      ( (parent.op == (re_std::uint32_t)op_or) &&
                        (truth_of(_outcome)) ) );

    return;
}

/**
 * @brief Says what a frame's node comes to, its children done.
 *
 * @param[in] _frame  the frame.
 * @return the outcome; an operand in trouble is the whole's trouble.
 *
 * What a frame's node comes to, its children done: a sequence's and a
 * pipeline's last child's outcome, a broken pipeline's the stage in trouble's;
 * an `and`'s and an `or`'s the operand that decided it, its status by its
 * truth; a `not`'s the opposite truth; a comparison's, its two operands'. An
 * operand in trouble is the whole's trouble.
 */
static
DOutcome
folded(
    const DFrame& _frame
)
{
    const re_std::uint32_t op = _frame.op;

    // a sequence, a pipeline, or trouble: the last outcome
    if ( (op == (re_std::uint32_t)op_seq)   ||
         (op == (re_std::uint32_t)op_pipe)  ||
         (_frame.last.status == STATUS_TROUBLE) )
    {
        return _frame.last;
    }

    // `and` or `or`: decided by the last
    if ( (op == (re_std::uint32_t)op_and) ||
         (op == (re_std::uint32_t)op_or) )
    {
        return decided(_frame.last.result,
                       truth_of(_frame.last));
    }

    // `not`
    if (op == (re_std::uint32_t)op_not)
    {
        const bool yes = !truth_of(_frame.last);

        return decided(DValue::of_truth(yes),
                       yes);
    }

    return compared(op,
                    _frame.first.result,
                    _frame.last.result);
}

/**
 * @brief The walk's entry to a node.
 *
 * @param[in,out] _ctx     the walk's state.
 * @param[in]     _term    the parsed term.
 * @param[in]     _node    the node entered.
 * @param[in]     _parent  its parent.
 * @return D_PARSE_EXPR_WALK_SKIP for a node whose children are not to be
 *         walked; D_PARSE_EXPR_WALK_STOP for one this step cannot run, the
 *         whole then in trouble; D_PARSE_EXPR_WALK_CONTINUE otherwise.
 *
 * Skipped where its pipeline is broken; a command run, its leaves skipped; a
 * sequence or a pipeline given a frame.
 */
static
int
enter(
    void*                            _ctx,
    const struct dj_parse_expr_term* _term,
    re_std::uint32_t                 _node,
    re_std::uint32_t                 _parent
)
{
    DWalk&                                 state = *static_cast<DWalk*>(_ctx);
    const struct dj_parse_expr_node* const node  =
        d_parse_expr_term_node(_term,
                               _node);

    (void)_parent;

    // a frame that broke: its rest skipped
    if ( (!state.frames.empty()) &&
         (state.frames.back().broken) )
    {
        return D_PARSE_EXPR_WALK_SKIP;
    }

    // a literal: its value, which needs no input
    if (node->kind == D_PARSE_EXPR_NODE_LEAF)
    {
        give(state,
             DOutcome{ literal_of(*state.code,
                                  _node,
                                  node), STATUS_YES,
                       std::string(), 0u, 0u });

        return D_PARSE_EXPR_WALK_SKIP;
    }

    // a command: run
    if ( (node->kind == D_PARSE_EXPR_NODE_APPLY) &&
         (node->op == (re_std::uint32_t)op_cmd) )
    {
        give(state,
             run_command(state,
                         _node,
                         input_of(state)));

        return D_PARSE_EXPR_WALK_SKIP;
    }

    // a construct with operands: a frame for it
    if ( (node->kind == D_PARSE_EXPR_NODE_APPLY) &&
         ( (node->op == (re_std::uint32_t)op_seq) ||
           ( (node->op >= (re_std::uint32_t)op_pipe)   &&
             (node->op <= (re_std::uint32_t)op_match)  &&
             (node->op != (re_std::uint32_t)op_group) ) ) )
    {
        const DOutcome none{ DValue(), STATUS_YES, std::string(), 0u, 0u };

        state.frames.push_back(DFrame{ _node, node->op, input_of(state), none,
                                       none, false, false });

        return D_PARSE_EXPR_WALK_CONTINUE;
    }

    // what this step cannot run: the whole is trouble, and the walk ends
    state.done     = trouble("this construct comes in a later step",
                             node);
    state.finished = true;

    return D_PARSE_EXPR_WALK_STOP;
}

/**
 * @brief The walk's exit from a node.
 *
 * @param[in,out] _ctx     the walk's state.
 * @param[in]     _term    the parsed term.
 * @param[in]     _node    the node left.
 * @param[in]     _parent  its parent.
 * @return D_PARSE_EXPR_WALK_CONTINUE, always.
 *
 * A sequence's or a pipeline's frame taken off, what its last child came to
 * given to its parent - a broken pipeline's, the stage in trouble's.
 */
static
int
leave(
    void*                            _ctx,
    const struct dj_parse_expr_term* _term,
    re_std::uint32_t                 _node,
    re_std::uint32_t                 _parent
)
{
    DWalk& state = *static_cast<DWalk*>(_ctx);

    (void)_parent;

    // not the frame's node
    if ( (state.frames.empty()) ||
         (state.frames.back().node != _node) )
    {
        return D_PARSE_EXPR_WALK_CONTINUE;
    }

    DOutcome done = folded(state.frames.back());

    // trouble the construct found itself is said at its span
    if ( (done.status == STATUS_TROUBLE) &&
         (done.length == 0u) )
    {
        const struct dj_parse_expr_node* const node =
            d_parse_expr_term_node(_term,
                                   _node);

        done.offset = (node != nullptr) ? node->offset : 0u;
        done.length = (node != nullptr) ? node->length : 0u;
    }

    state.frames.pop_back();
    give(state,
         done);

    return D_PARSE_EXPR_WALK_CONTINUE;
}

/**
 * @brief Folds a script's term from a node, with the commands and an input.
 *
 * @param[in] _script    the script, read without an error.
 * @param[in] _commands  the commands it may run.
 * @param[in] _root      the node the walk starts from: the root, or a block's
 *                       sequence.
 * @param[in] _input     the value it is given.
 * @return what the node came to; trouble where the walk could not finish.
 *
 * The term walked from the node, enter and leave folding each node into its
 * frame.
 */
static
DOutcome
fold(
    const DScript&   _script,
    const DCommands& _commands,
    re_std::uint32_t _root,
    const DValue&    _input
)
{
    DWalk state{ &_script, &_commands, _input, std::vector<DFrame>(),
                 DOutcome{ DValue(), STATUS_YES, std::string(), 0u, 0u },
                 false };

    // the walk did not finish
    if ( (!d_parse_expr_walk(_script.term(),
                             _root,
                             enter,
                             leave,
                             &state)) ||
         (!state.finished) )
    {
        return (state.finished)
               ? state.done
               : DOutcome{ DValue(), STATUS_TROUBLE,
                           "the script could not be walked", 0u, 0u };
    }

    return state.done;
}

/*
DBlock::DBlock
  Keeps what run needs and runs nothing: a copy of the script, cheap since its
copies share one held term, the table's address, the node, and its place.
*/
DBlock::DBlock(
    const DScript&   _script,
    const DCommands& _commands,
    re_std::uint32_t _node,
    std::size_t      _argument
)
    : m_script(_script),
      m_commands(&_commands),
      m_node(_node),
      m_argument(_argument)
{}

/*
DBlock::empty
  A `block` node of no child; a raw block of no text.
*/
bool DBlock::empty() const
{
    const struct dj_parse_expr_node* const node =
        d_parse_expr_term_node(m_script.term(),
                               m_node);

    // a raw block: its text
    if (raw())
    {
        return m_script.word(m_node).empty();
    }

    return ( (node == nullptr) ||
             (node->count == 0u) );
}

/*
DBlock::raw
  A leaf of the raw token's class.
*/
bool DBlock::raw() const
{
    const struct dj_parse_expr_node* const node =
        d_parse_expr_term_node(m_script.term(),
                               m_node);

    return ( (node != nullptr)                       &&
             (node->kind == D_PARSE_EXPR_NODE_LEAF)  &&
             (node->op == (re_std::uint32_t)token_raw) );
}

/*
DBlock::argument
  The count it was made with.
*/
std::size_t DBlock::argument() const
{
    return m_argument;
}

/*
DBlock::text
  The script's text over the node's span, its two braces left off.
*/
std::string DBlock::text() const
{
    const struct dj_parse_expr_node* const node =
        d_parse_expr_term_node(m_script.term(),
                               m_node);
    const std::string&                     all  = m_script.text();

    // no node, or a span the text does not hold, braces and all
    if ( (node == nullptr)            ||
         (node->length < 2u)          ||
         (node->offset > all.size())  ||
         (node->length > (all.size() - node->offset)) )
    {
        return std::string();
    }

    return all.substr((std::size_t)node->offset + 1u,
                      (std::size_t)node->length - 2u);
}

/*
DBlock::offset
  The node's offset, past its opening brace; 0 for no node.
*/
re_std::uint32_t DBlock::offset() const
{
    const struct dj_parse_expr_node* const node =
        d_parse_expr_term_node(m_script.term(),
                               m_node);

    return (node != nullptr) ? (node->offset + 1u) : 0u;
}

/*
DBlock::run
  The block's one child, its sequence, folded with the item as its seed;
nothing, status 0, for braces holding nothing; trouble at the block's span
for a raw block.
*/
DOutcome DBlock::run(
    const DValue& _item
) const
{
    // a raw block: its command's to read, not the interpreter's to run
    if (raw())
    {
        return trouble("a raw block is its command's to read",
                       d_parse_expr_term_node(m_script.term(),
                                              m_node));
    }

    // braces holding nothing: nothing, done
    if (empty())
    {
        return DOutcome{ DValue(), STATUS_YES, std::string(), 0u, 0u };
    }

    return fold(m_script,
                *m_commands,
                d_parse_expr_term_child(m_script.term(),
                                        m_node,
                                        0u),
                _item);
}

/*
evaluate
  A script with errors is trouble, its first error the message. Otherwise the
term is folded from its root.
*/
DOutcome
evaluate(
    const DScript&   _script,
    const DCommands& _commands,
    const DValue&    _input
)
{
    // a script with errors: trouble
    if (!_script.ok())
    {
        const DDiagnostic first = (_script.errors().empty())
                                 ? DDiagnostic{ "nothing to run", 0u, 0u }
                                 : _script.errors().front();

        return DOutcome{ DValue(), STATUS_TROUBLE, first.message, first.offset,
                         first.length };
    }

    return fold(_script,
                _commands,
                _script.root(),
                _input);
}

/*
evaluate_each
  The root's sequence taken apart here rather than by the walk, so that each
statement's outcome is seen as it comes: each child folded on its own, with
the input, as the sequence's frame would give it, and the sequence's own
rule kept - trouble in one does not stop the next. What the last came to is
what the sequence folds to, so a script comes to the same as with evaluate.
A text of no token is no statement here, where the reader refuses it as a
line (an operand missing at its end): a file of comments, or a blank line at
a prompt, runs nothing and is done.
*/
DOutcome
evaluate_each(
    const DScript&      _script,
    const DCommands&    _commands,
    const DStatementFn& _each,
    const DValue&       _input
)
{
    // no token, blanks and comments alone: no statement, nothing, done
    if (_script.tokens().empty())
    {
        return DOutcome{ DValue(), STATUS_YES, std::string(), 0u, 0u };
    }

    // a script with errors: as evaluate says
    if (!_script.ok())
    {
        return evaluate(_script,
                        _commands,
                        _input);
    }

    const struct dj_parse_expr_node* const root =
        d_parse_expr_term_node(_script.term(),
                               _script.root());

    // one statement: the root
    if ( (root == nullptr) ||
         (root->op != (re_std::uint32_t)op_seq) )
    {
        const DOutcome only = fold(_script,
                                   _commands,
                                   _script.root(),
                                   _input);

        (void)_each(only);

        return only;
    }

    DOutcome last{ DValue(), STATUS_YES, std::string(), 0u, 0u };

    // each statement, while the caller goes on
    for (re_std::uint32_t i = 0u; i < root->count; ++i)
    {
        last = fold(_script,
                    _commands,
                    d_parse_expr_term_child(_script.term(),
                                            _script.root(),
                                            i),
                    _input);

        // the caller stops
        if (!_each(last))
        {
            break;
        }
    }

    return last;
}

NS_END  // interp
NS_END  // djinterp


#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
