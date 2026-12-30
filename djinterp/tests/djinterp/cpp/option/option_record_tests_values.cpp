/*******************************************************************************
* djinterp [option]                               option_record_tests_values.cpp
*
*   What DOptionRecord::set makes of each kind of value: an integer of any
* width a long, or refused where a long does not hold it; a real a double; a
* text a string, and never a bool.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/cpp/option/option_record_tests_values.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.29
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "./option_record_tests.hpp"  // corresponding header

// std
#include <climits>  // LLONG_MAX, LLONG_MIN, LONG_MAX, LONG_MIN, UINT_MAX, ...
#include <string>   // std::string
#include <variant>  // std::holds_alternative


NS_DJINTERP
NS_TESTING

namespace
{

/**
 * @brief Whether a record takes an integer and gives it back as a long.
 *
 * @param[in] _value  the integer.
 * @return true when set says so, and as_long reads the same number.
 */
template<typename Integer>
bool
d_internal_record_keeps(
    Integer _value
)
{
    DOptionRecord record;

    return (record.set("n",
                       _value))                                         &&
           (std::holds_alternative<long>(*record.find("n")))            &&
           (record.as_long("n",
                           (_value == 0) ? 1L
                                         : 0L) == static_cast<long>(_value));
}

/**
 * @brief Whether a record refuses an integer, and holds nothing after.
 *
 * @param[in] _value  the integer.
 * @return true when it does.
 */
template<typename Integer>
bool
d_internal_record_refuses(
    Integer _value
)
{
    DOptionRecord record;

    return (!record.set("n",
                        _value))  &&
           (!record.has("n"))     &&
           (record.empty());
}

}   // namespace

/*
record_stores_integers_as_long
  Integers no wider than a long.
  Tests the following:
  - each width, signed and unsigned, at its ends and at 0, is read back
  - a char is an integer, its code
*/
bool
record_stores_integers_as_long()
{
    return (d_internal_record_keeps(0))                                 &&
           (d_internal_record_keeps(static_cast<signed char>(-128)))    &&
           (d_internal_record_keeps(static_cast<unsigned char>(255u)))  &&
           (d_internal_record_keeps(static_cast<short>(SHRT_MIN)))      &&
           (d_internal_record_keeps(
                static_cast<unsigned short>(USHRT_MAX)))                &&
           (d_internal_record_keeps(INT_MIN))                           &&
           (d_internal_record_keeps(INT_MAX))                           &&
           (d_internal_record_keeps(LONG_MIN))                          &&
           (d_internal_record_keeps(LONG_MAX))                          &&
           (d_internal_record_keeps('x'));
}

/*
record_stores_the_widest_integers
  Integers of types as wide as a long or wider, within its range.
  Tests the following:
  - a long long and an unsigned long long at the ends of a long's range
  - an unsigned long at the largest long
*/
bool
record_stores_the_widest_integers()
{
    return (d_internal_record_keeps(static_cast<long long>(LONG_MAX)))  &&
           (d_internal_record_keeps(static_cast<long long>(LONG_MIN)))  &&
           (d_internal_record_keeps(
                static_cast<unsigned long>(LONG_MAX)))                  &&
           (d_internal_record_keeps(
                static_cast<unsigned long long>(LONG_MAX)))             &&
           (d_internal_record_keeps(0ull));
}

/*
record_refuses_what_long_cannot_hold
  Integers past a long's range.
  Tests the following:
  - an unsigned long and an unsigned long long, one past the largest long and
    at their own ends
  - where a long is narrower than a long long, as on Windows, a long long one
    past either end, and an unsigned int past it
*/
bool
record_refuses_what_long_cannot_hold()
{
    const bool everywhere =
        (d_internal_record_refuses(
             static_cast<unsigned long>(LONG_MAX) + 1ul))       &&
        (d_internal_record_refuses(ULONG_MAX))                  &&
        (d_internal_record_refuses(
             static_cast<unsigned long long>(LONG_MAX) + 1ull)) &&
        (d_internal_record_refuses(ULLONG_MAX));

#if (LONG_MAX < LLONG_MAX)
    return (everywhere)                                                 &&
           (d_internal_record_refuses(
                static_cast<long long>(LONG_MAX) + 1ll))                &&
           (d_internal_record_refuses(
                static_cast<long long>(LONG_MIN) - 1ll))                &&
           (d_internal_record_refuses(5000000000ll))                    &&
           (d_internal_record_refuses(UINT_MAX));
#else
    return (everywhere)                           &&
           (d_internal_record_keeps(LLONG_MAX))   &&
           (d_internal_record_keeps(LLONG_MIN))   &&
           (d_internal_record_keeps(5000000000))  &&
           (d_internal_record_keeps(UINT_MAX));
#endif
}

/*
record_refusal_changes_nothing
  A refused integer under a key that has a value.
  Tests the following:
  - the value it had stands, of whichever kind, and no key is added
*/
bool
record_refusal_changes_nothing()
{
    DOptionRecord record;

    (void)record.set("size",
                     7);
    (void)record.set("title",
                     "box");

    return (!record.set("size",
                        ULLONG_MAX))               &&
           (!record.set("title",
                        ULLONG_MAX))               &&
           (!record.set("other",
                        ULLONG_MAX))               &&
           (record.as_long("size",
                           0L) == 7L)              &&
           (record.as_string("title",
                             "") == "box")         &&
           (record.size() == 2u);
}

/*
record_stores_reals_as_double
  Reals of each width.
  Tests the following:
  - a float, a double and a long double are each a double
  - a real is no integer, however whole
*/
bool
record_stores_reals_as_double()
{
    DOptionRecord record;

    const bool taken = (record.set("f",
                                   0.5f))  &&
                       (record.set("d",
                                   -2.25)) &&
                       (record.set("l",
                                   3.0L));

    return (taken)                                                &&
           (record.as_double("f",
                             0.0) == 0.5)                         &&
           (record.as_double("d",
                             0.0) == -2.25)                       &&
           (record.as_double("l",
                             0.0) == 3.0)                         &&
           (std::holds_alternative<double>(*record.find("l")))    &&
           (record.as_long("l",
                           -1L) == -1L);
}

/*
record_stores_texts_as_strings
  Texts, in each form a program has one.
  Tests the following:
  - a literal is a string, not a bool
  - so is a char array, a pointer to one that may be written to, and a
    std::string, copied or moved
  - a null pointer is the empty string
*/
bool
record_stores_texts_as_strings()
{
    DOptionRecord     record;
    char              room[8] = "array";
    char*             written = room;
    const char*       null    = nullptr;
    std::string       text    = "copied";
    const std::string fixed   = "const";

    const bool taken = (record.set("literal",
                                   "text"))                       &&
                       (record.set("array",
                                   room))                         &&
                       (record.set("pointer",
                                   written))                      &&
                       (record.set("null",
                                   null))                         &&
                       (record.set("string",
                                   text))                         &&
                       (record.set("fixed",
                                   fixed))                        &&
                       (record.set("moved",
                                   std::string("moved")));

    return (taken)                                                      &&
           (std::holds_alternative<std::string>(
                *record.find("literal")))                               &&
           (record.as_string("literal",
                             "") == "text")                             &&
           (record.as_string("array",
                             "") == "array")                            &&
           (record.as_string("pointer",
                             "") == "array")                            &&
           (record.has("null"))                                         &&
           (record.as_string("null",
                             "fallback").empty())                       &&
           (record.as_string("string",
                             "") == "copied")                           &&
           (text == "copied")                                           &&
           (record.as_string("fixed",
                             "") == "const")                            &&
           (record.as_string("moved",
                             "") == "moved");
}

/*
record_stores_bool_and_values_as_they_are
  A bool, and a value already one of a record's.
  Tests the following:
  - a bool is a bool, not an integer
  - a DOptionValue keeps its kind, and a value set again replaces the one
    before, of another kind too
*/
bool
record_stores_bool_and_values_as_they_are()
{
    DOptionRecord      record;
    const DOptionValue number = 9L;
    DOptionValue       title  = std::string("title");

    const bool taken = (record.set("on",
                                   true))    &&
                       (record.set("number",
                                   number))  &&
                       (record.set("title",
                                   title));

    const bool kept = (std::holds_alternative<bool>(*record.find("on")))  &&
                      (record.as_bool("on",
                                      false))                             &&
                      (record.as_long("on",
                                      -1L) == -1L)                        &&
                      (record.as_long("number",
                                      0L) == 9L)                          &&
                      (record.as_string("title",
                                        "") == "title");

    return (taken)                               &&
           (kept)                                &&
           (record.set("on",
                       "off"))                   &&
           (!record.as_bool("on",
                            false))              &&
           (record.as_string("on",
                             "") == "off")       &&
           (record.size() == 3u);
}

/*
option_record_values_block
  The section as DTest takes it.
*/
::djinterp::test::DBlockSpec
option_record_values_block()
{
    ::djinterp::test::DBlockSpec block;

    block.name       = "I. values";
    block.descriptor = "what set stores of each kind of value, and refuses";
    block.tests      = {
        { "record_stores_integers_as_long",
          "every width, signed or not, is read back as a long",
          &record_stores_integers_as_long },
        { "record_stores_the_widest_integers",
          "a wider type's value within a long's range is stored",
          &record_stores_the_widest_integers },
        { "record_refuses_what_long_cannot_hold",
          "an integer past a long's range is refused, not cut",
          &record_refuses_what_long_cannot_hold },
        { "record_refusal_changes_nothing",
          "what a key held before a refusal stands",
          &record_refusal_changes_nothing },
        { "record_stores_reals_as_double",
          "every real is a double, and no integer",
          &record_stores_reals_as_double },
        { "record_stores_texts_as_strings",
          "a text in any form is a string, never a bool",
          &record_stores_texts_as_strings },
        { "record_stores_bool_and_values_as_they_are",
          "a bool and a record's own value keep their kind",
          &record_stores_bool_and_values_as_they_are }
    };

    return block;
}

NS_END  // testing
NS_END  // djinterp
