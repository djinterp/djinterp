/*******************************************************************************
* djinterp [option]                               option_record_tests_record.cpp
*
*   A DOptionRecord as a whole: its readers and their fallbacks, its lookups,
* the braced list it can be written as, and overlay, the cascade.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/cpp/option/option_record_tests_record.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.29
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "./option_record_tests.hpp"  // corresponding header

// std
#include <string>  // std::string


NS_DJINTERP
NS_TESTING

/*
record_reads_or_falls_back
  Each reader, over each kind of value and none.
  Tests the following:
  - a reader gives a value of its own kind
  - it gives the fallback for each other kind, and for a key that is absent;
    no kind is turned into another
*/
bool
record_reads_or_falls_back()
{
    DOptionRecord record;

    const bool taken = (record.set("b", true))   &&
                       (record.set("l", 4))      &&
                       (record.set("d", 1.5))    &&
                       (record.set("s", "text"));

    return (taken)                                   &&
           (record.as_bool("b", false))              &&
           (!record.as_bool("l", false))             &&
           (!record.as_bool("d", false))             &&
           (!record.as_bool("s", false))             &&
           (record.as_bool("absent", true))          &&
           (record.as_long("l", -1L) == 4L)          &&
           (record.as_long("b", -1L) == -1L)         &&
           (record.as_long("d", -1L) == -1L)         &&
           (record.as_long("s", -1L) == -1L)         &&
           (record.as_long("absent", -2L) == -2L)    &&
           (record.as_double("d", 9.0) == 1.5)       &&
           (record.as_double("l", 9.0) == 9.0)       &&
           (record.as_double("absent", 8.0) == 8.0)  &&
           (record.as_string("s", "no") == "text")   &&
           (record.as_string("b", "no") == "no")     &&
           (record.as_string("absent", "no") == "no");
}

/*
record_finds_and_counts
  has, find, size and empty.
  Tests the following:
  - a new record is empty, and finds nothing
  - a key set twice is one key, and keys differ by case
  - find gives the value itself, which the next set changes
*/
bool
record_finds_and_counts()
{
    DOptionRecord record;

    const bool fresh = (record.empty())       &&
                       (record.size() == 0u)  &&
                       (!record.has("width")) &&
                       (record.find("width") == nullptr);

    (void)record.set("width", 80);
    (void)record.set("Width", 81);

    const DOptionValue* const found = record.find("width");

    (void)record.set("width", 120);

    return (fresh)                                 &&
           (!record.empty())                       &&
           (record.size() == 2u)                   &&
           (record.has("width"))                   &&
           (found != nullptr)                      &&
           (found == record.find("width"))         &&
           (*found == DOptionValue(120L))          &&
           (record.as_long("Width", 0L) == 81L);
}

/*
record_is_a_braced_list
  The record written as key and value pairs, as its header shows.
  Tests the following:
  - each pair is an entry, of the kind it was written in
  - no pair is an empty record
*/
bool
record_is_a_braced_list()
{
    const DOptionRecord record{ { { "width", 80L },
                                  { "title", std::string("box") } } };
    const DOptionRecord none{};

    return (record.size() == 2u)                       &&
           (record.as_long("width", 0L) == 80L)        &&
           (record.as_string("title", "") == "box")    &&
           (none.empty());
}

/*
record_overlay_is_the_cascade
  overlay.
  Tests the following:
  - a key of the record laid over wins, of another kind too; a key of either
    alone stands
  - neither record is changed, and an empty one changes nothing
*/
bool
record_overlay_is_the_cascade()
{
    const DOptionRecord base{ { { "width", 80L },
                                { "title", std::string("box") } } };
    const DOptionRecord over{ { { "width", 2.5 },
                                { "shown", true } } };
    const DOptionRecord none{};
    const DOptionRecord result = overlay(base,
                                         over);

    return (result.size() == 3u)                               &&
           (result.as_double("width", 0.0) == 2.5)             &&
           (result.as_string("title", "") == "box")            &&
           (result.as_bool("shown", false))                    &&
           (base.as_long("width", 0L) == 80L)                  &&
           (base.size() == 2u)                                 &&
           (over.size() == 2u)                                 &&
           (overlay(base, none).m_entries == base.m_entries)   &&
           (overlay(none, base).m_entries == base.m_entries);
}

/*
option_record_record_block
  The section as DTest takes it.
*/
::djinterp::test::DBlockSpec
option_record_record_block()
{
    ::djinterp::test::DBlockSpec block;

    block.name       = "II. the record";
    block.descriptor = "its readers, its lookups, a braced list, overlay";
    block.tests      = {
        { "record_reads_or_falls_back",
          "a reader gives its own kind, and the fallback for any other",
          &record_reads_or_falls_back },
        { "record_finds_and_counts",
          "has, find, size and empty agree",
          &record_finds_and_counts },
        { "record_is_a_braced_list",
          "a record written as pairs has each",
          &record_is_a_braced_list },
        { "record_overlay_is_the_cascade",
          "the record laid over wins, key by key",
          &record_overlay_is_the_cascade }
    };

    return block;
}

NS_END  // testing
NS_END  // djinterp
