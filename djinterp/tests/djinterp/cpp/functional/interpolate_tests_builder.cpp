/*******************************************************************************
* djinterp [functional]                            interpolate_tests_builder.cpp
*
* Section 7 - the lazy `interpolation` functor: a bound template plus a
* resolver chain carried in the type, forced by a terminal.  Verifies the
* interpolate() seed (identity passthrough), a single frame, the inline-bindings
* convenience overload, chained frames collapsing into one pass, frame priority,
* partial render, interpolate_if (open / closed gate), .recursive(), .into(),
* the string conversion, template_view() / resolver() accessors,
* make_interpolation, a non-default scanner, and constexpr construction.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/interpolate_tests_builder.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.08
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <string>  // std::string
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "interpolate_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

/*
test_builder_identity
  A seeded interpolation with no bindings reproduces the template.
*/
bool
test_builder_identity()
{
    const auto _i = ::djinterp::interpolate<char>(sv("{a}"));

    D_INTERP_CHECK(_i.str() == "{a}");
    D_INTERP_CHECK(_i.template_view() == "{a}");

    return true;
}

/*
test_builder_single_frame
  A single appended resolver frame resolves its key.
*/
bool
test_builder_single_frame()
{
    const auto _r = ::djinterp::interpolate<char>(sv("{a}"))
                        .interpolate(::djinterp::DMapResolver<char>{ {"a",
                                                                      "1"} })
                        .str();

    D_INTERP_CHECK(_r == "1");

    return true;
}

/*
test_builder_bindings_convenience
  The inline {key,value} overload is a convenience over the resolver form.
*/
bool
test_builder_bindings_convenience()
{
    const auto _r = ::djinterp::interpolate<char>(sv("{a}"))
                        .interpolate({ {"a", "1"} })
                        .str();

    D_INTERP_CHECK(_r == "1");

    return true;
}

/*
test_builder_chain_frames
  Consecutive frames collapse into a single pass.
*/
bool
test_builder_chain_frames()
{
    const auto _r = ::djinterp::interpolate<char>(sv("{a}{b}"))
                        .interpolate({ {"a", "1"} })
                        .interpolate({ {"b", "2"} })
                        .str();

    D_INTERP_CHECK(_r == "12");

    return true;
}

/*
test_builder_frame_order
  An earlier frame wins over a later one for the same key.
*/
bool
test_builder_frame_order()
{
    const auto _r = ::djinterp::interpolate<char>(sv("{a}"))
                        .interpolate({ {"a", "first"} })
                        .interpolate({ {"a", "second"} })
                        .str();

    D_INTERP_CHECK(_r == "first");

    return true;
}

/*
test_builder_partial
  Unknown keys pass through the whole chain.
*/
bool
test_builder_partial()
{
    const auto _r = ::djinterp::interpolate<char>(sv("{a}{b}"))
                        .interpolate({ {"a", "1"} })
                        .str();

    D_INTERP_CHECK(_r == "1{b}");

    return true;
}

/*
test_builder_if_open
  interpolate_if with an open gate resolves the key.
*/
bool
test_builder_if_open()
{
    const auto _r = ::djinterp::interpolate<char>(sv("{a}"))
                        .interpolate_if(
                        pred_is_a{},
                        ::djinterp::DMapResolver<char>{ {"a", "1"} })
                        .str();

    D_INTERP_CHECK(_r == "1");

    return true;
}

/*
test_builder_if_closed
  interpolate_if with a closed gate leaves the placeholder.
*/
bool
test_builder_if_closed()
{
    const auto _r = ::djinterp::interpolate<char>(sv("{z}"))
                        .interpolate_if(
                        pred_is_a{},
                        ::djinterp::DMapResolver<char>{ {"z", "1"} })
                        .str();

    D_INTERP_CHECK(_r == "{z}");

    return true;
}

/*
test_builder_recursive
  .recursive() wraps the chain so resolved values are themselves interpolated.
*/
bool
test_builder_recursive()
{
    const auto _r = ::djinterp::interpolate<char>(sv("{a}"))
                        .interpolate({ {"a", "{b}"}, {"b", "B"} })
                        .recursive()
                        .str();

    D_INTERP_CHECK(_r == "B");

    return true;
}

/*
test_builder_into
  .into() renders into a caller-supplied sink.
*/
bool
test_builder_into()
{
    std::string _out;
    ::djinterp::DInterpStringSink<char> _sink(_out);

    ::djinterp::interpolate<char>(sv("{a}"))
        .interpolate({ {"a", "1"} })
        .into(_sink);

    D_INTERP_CHECK(_out == "1");

    return true;
}

/*
test_builder_conversion
  Conversion to a string forces a render (the value face).
*/
bool
test_builder_conversion()
{
    const std::string _s =
        ::djinterp::interpolate<char>(sv("{a}")).interpolate({ {"a", "1"} });

    D_INTERP_CHECK(_s == "1");

    return true;
}

/*
test_builder_accessors
  template_view() and resolver() expose the bound state.
*/
bool
test_builder_accessors()
{
    const auto _i =
        ::djinterp::interpolate<char>(sv("{a}"))
            .interpolate(::djinterp::DMapResolver<char>{ {"a", "1"} });

    D_INTERP_CHECK(_i.template_view() == "{a}");
    // the bound resolver chain is callable and resolves as expected
    D_INTERP_CHECK(_i.resolver()(sv("a")).found());
    D_INTERP_CHECK(_i.resolver()(sv("a")).value() == "1");

    return true;
}

/*
test_builder_make_interpolation
  make_interpolation seeds with a resolver already bound.
*/
bool
test_builder_make_interpolation()
{
    const auto _r = ::djinterp::make_interpolation<char>(
                        sv("{a}"),
                        ::djinterp::DMapResolver<char>{ {"a", "1"} })
                        .str();

    D_INTERP_CHECK(_r == "1");

    return true;
}

/*
test_builder_custom_scanner
  The placeholder syntax is a scanner knob on the seed.
*/
bool
test_builder_custom_scanner()
{
    const auto _r =
        ::djinterp::interpolate<char, ::djinterp::DSigilScanner<char>>(sv("$a"))
            .interpolate({ {"a", "1"} })
            .str();

    D_INTERP_CHECK(_r == "1");

    return true;
}

/*
test_builder_constexpr
  Construction and template_view() are constant expressions.
*/
bool
test_builder_constexpr()
{
    constexpr auto _i = ::djinterp::interpolate<char>(sv("{a}"));
    D_STATIC_ASSERT(_i.template_view() == "{a}",
                    "interpolate() + template_view() at compile time");

    return true;
}

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

/*
builder_block
  This file's block of the suite: its name, what it covers and its tests.
*/
dt::DBlockSpec
builder_block()
{
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    return dt::DBlockSpec{
        "builder",
        "the lazy interpolation functor and its terminals",
        {
            { "identity",         "a seeded interpolation reproduces the template", &test_builder_identity },
            { "single_frame",     "a single frame resolves its key",              &test_builder_single_frame },
            { "bindings",         "the inline {k,v} overload is a convenience",    &test_builder_bindings_convenience },
            { "chain_frames",     "consecutive frames collapse into one pass",     &test_builder_chain_frames },
            { "frame_order",      "an earlier frame wins for the same key",        &test_builder_frame_order },
            { "partial",          "unknown keys pass through the chain",          &test_builder_partial },
            { "if_open",          "interpolate_if with an open gate resolves",     &test_builder_if_open },
            { "if_closed",        "interpolate_if with a closed gate passes",      &test_builder_if_closed },
            { "recursive",        ".recursive() interpolates resolved values",     &test_builder_recursive },
            { "into",             ".into() renders into a caller sink",           &test_builder_into },
            { "conversion",       "string conversion forces a render",            &test_builder_conversion },
            { "accessors",        "template_view() / resolver() expose state",     &test_builder_accessors },
            { "make",             "make_interpolation seeds with a resolver",      &test_builder_make_interpolation },
            { "custom_scanner",   "the placeholder syntax is a scanner knob",      &test_builder_custom_scanner },
            { "constexpr",        "construction + template_view() at compile time", &test_builder_constexpr }
        }
    };
#else
    return dt::DBlockSpec{ "builder", "the lazy functor (requires C++17)", {} };
#endif
}

NS_END  // testing
NS_END  // djinterp
