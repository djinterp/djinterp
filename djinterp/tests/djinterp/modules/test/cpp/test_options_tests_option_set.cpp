/*******************************************************************************
* djinterp [test]                              test_options_tests_option_set.cpp
*
*   Sections B.II / B.III / B.IV - the option set's defaults, read through the
* free accessor seam.  default_test_options() yields a fully-defaulted set, and
* every accessor is exercised against it: the numbering / timing knobs, the
* layout knobs, presentation, destinations, filtering, the format templates, the
* packaging knobs (including the compress_opts / archive_opts bundles, exercised
* for reference stability since their contents are backend-specific), and the
* empty route list.  Reading the defaults through the accessors covers both the
* documented floor and every accessor body; the keyed get<>/set<> are checked
* against the same members.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_options_tests_option_set.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.06
*                                                            revised: 2026.12.21
*******************************************************************************/

// djinterp
#include "test_options_tests.hpp"  // corresponding header
// std
#include <cstring>  // std::memset
#include <string>   // std::string


NS_DJINTERP
NS_TESTING

// tests_opt_defaults_numbering_timing
//   numbering on, ordinal style, timing off, automatic unit.
bool tests_opt_defaults_numbering_timing()
{
    bool ok = true;
    dt::DTestOptionSet o = dt::default_test_options();

    ok = D_TO_CHECK(dt::numbering(o)    == true)                          && ok;
    ok = D_TO_CHECK(dt::number_style(o) == dt::DTestNumberStyle::ordinal)&& ok;
    ok = D_TO_CHECK(dt::show_timing(o)  == false)                         && ok;
    ok = D_TO_CHECK(dt::time_unit(o)    == dt::DTestTimeUnit::automatic) && ok;

    return ok;
}

// tests_opt_defaults_layout
//   80-column, word-wrapped, word mode, indent 2.
bool tests_opt_defaults_layout()
{
    bool ok = true;
    dt::DTestOptionSet o = dt::default_test_options();

    ok = D_TO_CHECK(dt::line_width(o)   == static_cast<std::size_t>(80)) && ok;
    ok = D_TO_CHECK(dt::word_wrap(o)    == true)                         && ok;
    ok = D_TO_CHECK(dt::wrap_mode(o)    == dt::DTestWrapMode::word)     && ok;
    ok = D_TO_CHECK(dt::indent_width(o) == static_cast<std::size_t>(2))  && ok;

    return ok;
}

// tests_opt_defaults_presentation
//   colour on a terminal (the knob's), plain-text document.
bool tests_opt_defaults_presentation()
{
    bool ok = true;
    dt::DTestOptionSet o = dt::default_test_options();

    ok = D_TO_CHECK(dt::color(o)    == dt::DTestColor::automatic) && ok;
    ok = D_TO_CHECK(dt::document(o) == dt::test_doc_type::text)  && ok;

    return ok;
}

// tests_opt_defaults_destinations
//   the console sink, no output file.
bool tests_opt_defaults_destinations()
{
    bool ok = true;
    dt::DTestOptionSet o = dt::default_test_options();

    ok = D_TO_CHECK(dt::sinks(o)       == dt::DTestSink::console) && ok;
    ok = D_TO_CHECK(dt::output_path(o) == std::string())         && ok;

    return ok;
}

// tests_opt_ostream_slot
//   the ostream slot: none by default; set, read back by key and by its
// accessor; and write_report writes there rather than to the file given.
bool tests_opt_ostream_slot()
{
    bool                ok = true;
    dt::DTestOptionSet o  = dt::default_test_options();

    ok = D_TO_CHECK(o.ostream == nullptr)                             && ok;
    ok = D_TO_CHECK(dt::report_ostream(o) == nullptr)                 && ok;

    ::dj_ostream       os;
    ::dj_ostream_fixed fixed;
    char               text[64];

    std::memset(text, 0, sizeof(text));
    ok = D_TO_CHECK(d_ostream_init_fixed(&os, &fixed, text, sizeof(text),
                                         1) == 1)                     && ok;

    o.set<dt::DTestOption::ostream>(&os);
    ok = D_TO_CHECK(o.get<dt::DTestOption::ostream>() == &os)         && ok;
    ok = D_TO_CHECK(dt::report_ostream(o) == &os)                     && ok;

    // the ostream wins over the file, which is never touched
    dt::internal::write_report(o, nullptr, "to the stream", 13);
    dt::internal::write_reportf(o, nullptr, " %d", 42);
    dt::internal::flush_report(o);
    ok = D_TO_CHECK(std::string(text) == "to the stream 42")          && ok;
    (void)d_ostream_close(&os);

    return ok;
}

// tests_opt_defaults_filtering
//   show all, no failure cap, do not stop on failure.
bool tests_opt_defaults_filtering()
{
    bool ok = true;
    dt::DTestOptionSet o = dt::default_test_options();

    ok = D_TO_CHECK(dt::show(o)            == dt::DTestShow::all)         && ok;
    ok = D_TO_CHECK(dt::max_failures(o)    == static_cast<std::size_t>(0))&& ok;
    ok = D_TO_CHECK(dt::stop_on_failure(o) == false)                     && ok;

    return ok;
}

// tests_opt_defaults_formats
//   the three default {key} templates.
bool tests_opt_defaults_formats()
{
    bool ok = true;
    dt::DTestOptionSet o = dt::default_test_options();

    ok = D_TO_CHECK(dt::format_test(o)
                    == "{index}. {name} [{status}] {duration}") && ok;
    ok = D_TO_CHECK(dt::format_module(o)  == "{name}")                    && ok;
    ok = D_TO_CHECK(dt::format_summary(o) ==
                    "{passed}/{total} passed, {failed} failed, "
                    "{skipped} skipped") && ok;

    return ok;
}

// tests_opt_defaults_packaging
//   what the build's packaging knobs give (cfg_test_options.h, falling back to
// cfg_output_packaging.h): unpacked, gzip codec and zip container when no knob
// is set; the container knob's gz and tar.gz land on the right enumerators;
// the entry knobs reach archive_opts only when set; whole-run split; the
// option-bundle accessors return stable references.
bool tests_opt_defaults_packaging()
{
    bool ok = true;
    dt::DTestOptionSet o = dt::default_test_options();

    // the knobs, as the constructor converts them
    ok = D_TO_CHECK(dt::pack(o) ==
                    static_cast<dt::DTestOutputPack>(
                        D_INTERNAL_TEST_OUTPUT_PACK)) && ok;
    ok = D_TO_CHECK(dt::compressor(o) ==
                    static_cast<dt::DTestCompressor>(
                        D_INTERNAL_TEST_OUTPUT_CODEC)) && ok;

    // the container knob speaks dj_format_id, which orders gz and tar.gz the
    // other way round from DTestArchiveFormat
#if   ( D_CFG_NORM(D_CFG_TEST_OUTPUT_FORMAT) == 2 )
    ok = D_TO_CHECK(dt::archive_format(o) ==
                    dt::DTestArchiveFormat::gz) && ok;
#elif ( D_CFG_NORM(D_CFG_TEST_OUTPUT_FORMAT) == 3 )
    ok = D_TO_CHECK(dt::archive_format(o) ==
                    dt::DTestArchiveFormat::tar_gz) && ok;
#else
    ok = D_TO_CHECK(dt::archive_format(o) ==
                    static_cast<dt::DTestArchiveFormat>(
                        D_CFG_NORM(D_CFG_TEST_OUTPUT_FORMAT))) && ok;
#endif

    // with no knob set: unpacked, gzip, zip
#if ( (D_CFG_NORM(D_CFG_TEST_OUTPUT_PACK) == 0)   &&                          \
      (D_CFG_NORM(D_CFG_TEST_OUTPUT_CODEC) == 3)  &&                          \
      (D_CFG_NORM(D_CFG_TEST_OUTPUT_FORMAT) == 0) )
    ok = D_TO_CHECK(dt::pack(o) == dt::DTestOutputPack::none) && ok;
    ok = D_TO_CHECK(dt::compressor(o) == dt::DTestCompressor::gzip) && ok;
    ok = D_TO_CHECK(dt::archive_format(o) ==
                    dt::DTestArchiveFormat::zip) && ok;
#endif

    // the entry knobs: set, they are archive_opts'; unset, archive_opts leaves
    // its own knob unset for cfg_archive.h to fill
#if ( D_INTERNAL_TEST_OUTPUT_STORE_ONLY >= 0 )
    ok = D_TO_CHECK(dt::archive_opts(o).store_only ==
                    D_INTERNAL_TEST_OUTPUT_STORE_ONLY) && ok;
#else
    ok = D_TO_CHECK(dt::archive_opts(o).store_only ==
                    D_ARCHIVE_KNOB_UNSET) && ok;
#endif
#if ( D_INTERNAL_TEST_OUTPUT_LEVEL >= 0 )
    ok = D_TO_CHECK(dt::archive_opts(o).level ==
                    D_INTERNAL_TEST_OUTPUT_LEVEL) && ok;
#else
    ok = D_TO_CHECK(dt::archive_opts(o).level ==
                    D_ARCHIVE_KNOB_UNSET) && ok;
#endif

    ok = D_TO_CHECK(dt::split(o)      == dt::DTestOutputSplit::whole_run) && ok;

    // compress_opts / archive_opts: exercise the accessors (their contents are
    // backend-specific, so assert only that each returns a stable reference).
    ok = D_TO_CHECK(&dt::compress_opts(o) == &dt::compress_opts(o)) && ok;
    ok = D_TO_CHECK(&dt::archive_opts(o)  == &dt::archive_opts(o))  && ok;

    return ok;
}

// tests_opt_defaults_routes
//   no routes by default.
bool tests_opt_defaults_routes()
{
    bool ok = true;
    dt::DTestOptionSet o = dt::default_test_options();

    ok = D_TO_CHECK(dt::routes(o).empty()) && ok;

    return ok;
}

// tests_opt_keyed_access
//   one shape at every level: set<key>() writes the member the key names, and
// get<key>(), the member and the free accessor all read it back.
bool tests_opt_keyed_access()
{
    bool ok = true;
    dt::DTestOptionSet o = dt::default_test_options();

    // the members exist at every level the module compiles at
    bool dt::DTestOptionSet::* const member_show_timing =
        &dt::DTestOptionSet::show_timing;
    (void)member_show_timing;

    o.set<dt::DTestOption::line_width>(static_cast<std::size_t>(100));
    ok = D_TO_CHECK(o.line_width == 100u) && ok;
    ok = D_TO_CHECK(o.get<dt::DTestOption::line_width>() == 100u) && ok;
    ok = D_TO_CHECK(dt::line_width(o) == 100u) && ok;

    o.set<dt::DTestOption::show>(dt::DTestShow::failures_only);
    ok = D_TO_CHECK(o.show == dt::DTestShow::failures_only) && ok;

    o.set<dt::DTestOption::output_file>(std::string("keyed.txt"));
    ok = D_TO_CHECK(o.output_path == "keyed.txt") && ok;
    ok = D_TO_CHECK(dt::output_path(o) == "keyed.txt") && ok;

    o.set<dt::DTestOption::destination>(dt::DTestSink::console);
    ok = D_TO_CHECK(o.get<dt::DTestOption::destination>() ==
                    dt::DTestSink::console) && ok;

    // a member written directly reads back through its key
    o.color = dt::DTestColor::never;
    ok = D_TO_CHECK(o.get<dt::DTestOption::color>() ==
                    dt::DTestColor::never) && ok;

    return ok;
}

NS_END  // testing
NS_END  // djinterp
