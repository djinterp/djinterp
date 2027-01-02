/*******************************************************************************
* djinterp [math]                                         t_expr_memory_face.cpp
*
* Tests for memory kept back (math/cpp/expr/memory_reserve.hpp): what the
* run-time expression language does where it runs out.
*   - a reserve by itself: of nothing, of more than there is, one in another,
*     and the new-handler there was, asked again where nothing is left to give
*     up;
*   - a text parsed, simplified and differentiated, its antiderivative found and
*     its integral, in C++ under a reserve, with every amount of memory from
*     none to what each takes: the answer it has with enough, or the error
*     no_memory, and nothing left behind;
*   - and the same of the calls for C, which keep D_CFG_MATH_EXPR_MEMORY_RESERVE
*     bytes each where that is not 0, and else catch what is thrown.
*   Build (from the repo root), at any level from C++98, as the entry's test is
* (t_expr_entry_face.cpp), with the knob and the two sources; and once more
* without exceptions, all three with
*     -fno-exceptions -DD_CFG_MATH_EXPR_MEMORY_RESERVE=65536
* where a reserve alone keeps the program from ending:
*     c++ -std=c++11 -DD_CFG_MATH_EXPR_COMPILED=1 -Iinc                       \
*         tests/djinterp/modules/math/cpp/expr/t_expr_memory_face.cpp         \
*         src/djinterp/modules/math/cpp/expr/expr_entry.cpp                   \
*         src/djinterp/modules/math/cpp/expr/expr.cpp                         \
*         *.o -o t_memory
*
*
* requires:  C++98 <--> C++26
* path:      /tests/djinterp/modules/math/cpp/expr/t_expr_memory_face.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "../../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../../inc/djinterp/modules/math/c/expr/expr.h"  // the entry
#include "../../../../../../inc/djinterp/modules/math/config/cpp/expr/cfg_expr.h"  // the knobs
// std
#include <cstdio>  // std::printf


namespace
{
    long g_checks   = 0;
    long g_failures = 0;
}  // namespace

#if ( (D_ENV_LANG_IS_CPP11_OR_HIGHER) && (D_CFG_MATH_EXPR_ENTRY) )

// std
#include <cmath>    // std::fabs
#include <cstddef>  // std::size_t
#include <cstdlib>  // std::exit, std::free, std::malloc
#include <cstring>  // std::memcpy
#include <new>      // std::bad_alloc, std::new_handler, std::nothrow_t
#include <string>   // std::string
// djinterp
#include "../../../../../../inc/djinterp/modules/math/cpp/expr/expr.hpp"  // the language
// re_std
#include "../../../../../../inc/re_std/config.hpp"  // RE_STD_HAS_EXCEPTIONS

namespace m = djinterp::math;


//==============================================================================
// 1.  A PROGRAM WITH SO MUCH MEMORY
//==============================================================================

namespace
{
    // g_used, g_most, g_without
    //   the bytes operator new has given and not had back; the most it may
    // have given at a time; and how often it had not enough to give.
    std::size_t g_used    = 0u;
    std::size_t g_most    = static_cast<std::size_t>(-1);
    std::size_t g_without = 0u;

    // g_head
    //   constant: what stands before each block: its size, in as many bytes as
    // keep what follows aligned.
    const std::size_t g_head = 16u;

    // d_tests_new
    //   operator new as the standard has it: asked again as long as there is a
    // new-handler; null where there is none.
    void*
    d_tests_new(
        std::size_t _size
    )
    {
        while ( (g_most < g_used) ||
                (g_most - g_used < _size) )
        {
            const std::new_handler handler = std::get_new_handler();

            ++g_without;

            if (handler == D_NULLPTR)
            {
                return D_NULLPTR;
            }

            handler();
        }

        char* const block = static_cast<char*>(std::malloc(g_head + _size));

        if (block == D_NULLPTR)
        {
            return D_NULLPTR;
        }

        g_used += _size;
        std::memcpy(block, &_size, sizeof(_size));

        return block + g_head;
    }

    // d_tests_delete
    //   operator delete's: the block, and its size with it.
    void
    d_tests_delete(
        void* _block
    )
    {
        if (_block != D_NULLPTR)
        {
            char* const block = static_cast<char*>(_block) - g_head;
            std::size_t size  = 0u;

            std::memcpy(&size, block, sizeof(size));
            g_used -= size;
            std::free(block);
        }

        return;
    }
}  // namespace

// operator new, operator delete
//   the program's own. Where memory has run out the one throws, or, in a build
// without exceptions, ends the program, as the library's does.
void*
operator new(
    std::size_t _size
)
{
    void* const block = d_tests_new(_size);

    if (block == D_NULLPTR)
    {
#if RE_STD_HAS_EXCEPTIONS
        throw std::bad_alloc();
#else
        std::printf("t_expr_memory_face: the program ends, 1 failures\n");
        std::exit(1);
#endif  // RE_STD_HAS_EXCEPTIONS
    }

    return block;
}

void*
operator new(
    std::size_t           _size,
    const std::nothrow_t& _nothrow
) noexcept
{
    static_cast<void>(_nothrow);

    return d_tests_new(_size);
}

void
operator delete(
    void* _block
) noexcept
{
    d_tests_delete(_block);

    return;
}

void
operator delete(
    void*       _block,
    std::size_t _size
) noexcept
{
    static_cast<void>(_size);
    d_tests_delete(_block);

    return;
}

void
operator delete(
    void*                 _block,
    const std::nothrow_t& _nothrow
) noexcept
{
    static_cast<void>(_nothrow);
    d_tests_delete(_block);

    return;
}

namespace
{
    //==========================================================================
    // 2.  REPORTING
    //==========================================================================

    // d_tests_expect
    //   one check, reported where it fails.
    void
    d_tests_expect(
        bool        _ok,
        const char* _what,
        int         _line
    )
    {
        ++g_checks;

        // report the first few failures with what was checked, and where
        if (!_ok)
        {
            ++g_failures;

            if (g_failures <= 40)
            {
                std::printf("  FAIL line %d: %s\n", _line, _what);
            }
        }

        return;
    }

    #define D_TESTS_EXPECT(ok, what)                                          \
        d_tests_expect((ok), (what), __LINE__)

    //==========================================================================
    // 3.  A RESERVE BY ITSELF
    //==========================================================================

    // g_asked
    //   how often the program's own new-handler was.
    int g_asked = 0;

    // d_tests_handler
    //   the program's own: it finds 100 bytes more, three times.
    void
    d_tests_handler()
    {
        ++g_asked;
        g_most += ( (g_asked <= 3) ? 100u : 0u );

        if (g_asked > 3)
        {
            std::set_new_handler(D_NULLPTR);
        }

        return;
    }

    // d_tests_reserve
    //   of nothing, of more than there is, one in another, and the handler
    // there was.
    void
    d_tests_reserve()
    {
        const std::size_t before = g_used;

        D_TESTS_EXPECT( (!m::expr_memory_reserve::is_short()),
                        "no reserve: nothing short");
        {
            const m::expr_memory_reserve none(0u);

            D_TESTS_EXPECT( (!none.ran_out())                      &&
                            (!m::expr_memory_reserve::is_short())  &&
                            (g_used == before),
                            "a reserve of nothing: nothing kept");
        }

        g_most = g_used + 1000u;
        {
            const m::expr_memory_reserve more(2000u);

            D_TESTS_EXPECT( (more.ran_out()) &&
                            (m::expr_memory_reserve::is_short()),
                            "more than there is: it ran out at once");
        }
        {
            const m::expr_memory_reserve outer(400u);
            void*                        block = D_NULLPTR;
            {
                const m::expr_memory_reserve inner(400u);

                D_TESTS_EXPECT( (g_used == before + 800u)  &&
                                (!outer.ran_out())         &&
                                (!inner.ran_out()),
                                "one in another: both kept");
                block = ::operator new(500u, std::nothrow);
                D_TESTS_EXPECT( (block != D_NULLPTR)       &&
                                (inner.ran_out())          &&
                                (!outer.ran_out())         &&
                                (g_used == before + 900u)  &&
                                (m::expr_memory_reserve::is_short()),
                                "the inner one given up first");
                ::operator delete(block);
                block = ::operator new(900u, std::nothrow);
                D_TESTS_EXPECT( (block != D_NULLPTR) &&
                                (outer.ran_out()),
                                "then the outer one");
            }

            D_TESTS_EXPECT( (m::expr_memory_reserve::is_short()),
                            "the outer one innermost again");
            D_TESTS_EXPECT( (::operator new(900u, std::nothrow) == D_NULLPTR),
                            "nothing left to give up: null, as before");
            ::operator delete(block);
        }

        D_TESTS_EXPECT( (g_used == before) &&
                        (!m::expr_memory_reserve::is_short()),
                        "given back");

        // the program's own handler, once the reserve is given up
        std::set_new_handler(&d_tests_handler);
        g_most = g_used + 1000u;
        {
            const m::expr_memory_reserve kept(500u);
            void* const                  block = ::operator new(1300u,
                                                                std::nothrow);

            D_TESTS_EXPECT( (block != D_NULLPTR)  &&
                            (kept.ran_out())      &&
                            (g_asked == 3),
                            "the program's own handler, once nothing is left");
            ::operator delete(block);
        }

        g_most = static_cast<std::size_t>(-1);
        std::set_new_handler(D_NULLPTR);

        return;
    }

    //==========================================================================
    // 4.  THE LANGUAGE UNDER ONE
    //==========================================================================

    // g_texts
    //   what is worked on: each with an antiderivative and an integral from 1
    // to 2.
    const char* const g_texts[] =
    {
        "sin(x) ^ 2 / 3 + x * exp(-x ^ 2)",
        "(x + 1) / (x ^ 2 + x + 1) ^ 2",
        "x ^ a + sum(k * x, k, 1, 4) + limit(sin(k) / k, k, 0)"
    };

    // d_tests_work
    //   enum: what is done with a text.
    enum class d_tests_work
    {
        parsed      = 0,
        simplified  = 1,
        derived     = 2,
        antiderived = 3,
        integrated  = 4
    };

    // d_tests_same
    //   whether two terms have the same value where x is 0.7 and a is 1.3.
    bool
    d_tests_same(
        const m::expr& _a,
        const m::expr& _b
    )
    {
        const m::expr_bindings       at = m::at("x", 0.7).at("a", 1.3);
        const m::expr_result<double> a  = _a.eval<double>(at);
        const m::expr_result<double> b  = _b.eval<double>(at);

        return ( (a.is_ok())  &&
                 (b.is_ok())  &&
                 (std::fabs(a.value() - b.value()) <=
                      1e-12 * std::fabs(b.value())) );
    }

    // d_tests_in_cpp
    //   _work on _text in C++, with _most bytes for it and _kept of them kept
    // back: what it comes to; "memory" where they do not do, with an error that
    // says so, or an answer not simplified all the way, but as good.
    std::string
    d_tests_in_cpp(
        d_tests_work       _work,
        const std::string& _text,
        std::size_t        _kept,
        std::size_t        _most
    )
    {
        const m::expr given = m::parse(_text);
        const m::expr from  = m::parse("1");
        const m::expr to    = m::parse("2");
        const m::expr all   = given.diff("x", 2u);
        m::expr       made  = from;
        bool          cut   = false;

        g_most = ( (_most < static_cast<std::size_t>(-1) - g_used)
                       ? g_used + _most
                       : _most );

#if RE_STD_HAS_EXCEPTIONS
        try
#endif  // RE_STD_HAS_EXCEPTIONS
        {
            const m::expr_memory_reserve kept(_kept);

            // not even that much
            if (kept.ran_out())
            {
                g_most = static_cast<std::size_t>(-1);

                return "memory";
            }

            switch (_work)
            {
                case d_tests_work::parsed:
                    made = m::parse(_text);
                    break;
                case d_tests_work::simplified:
                    made = given.simplify();
                    break;
                case d_tests_work::derived:
                    made = given.diff("x", 2u);
                    break;
                case d_tests_work::antiderived:
                    made = given.antiderivative("x");
                    break;
                case d_tests_work::integrated:
                default:
                    made = given.integral("x", from.term(), to.term());
                    break;
            }

            cut = kept.ran_out();
        }
#if RE_STD_HAS_EXCEPTIONS
        catch (const std::bad_alloc&)
        {
            g_most = static_cast<std::size_t>(-1);

            return "thrown";
        }
#endif  // RE_STD_HAS_EXCEPTIONS

        g_most = static_cast<std::size_t>(-1);

        // an error, or where memory ran out what is worth the same
        if ( (!made.ok()) || (cut) )
        {
            return ( ( (made.ok())
                           ? d_tests_same(made,
                                          (_work == d_tests_work::derived)
                                              ? all
                                              : given)
                           : (made.error().status ==
                                  m::expr_status::no_memory) )
                         ? "memory"
                         : "an answer that is not right" );
        }

        return made.str();
    }

    // d_tests_in_c
    //   the same by the calls for C, which keep what the knob says.
    std::string
    d_tests_in_c(
        d_tests_work       _work,
        const std::string& _text,
        std::size_t        _most
    )
    {
        struct dj_math_expr*      from[3] = { D_NULLPTR, D_NULLPTR, D_NULLPTR };
        const char* const         text[3] = { _text.c_str(), "1", "2" };
        const std::size_t         size[3] = { _text.size(), 1u, 1u };
        struct dj_math_expr*      made    = D_NULLPTR;
        struct dj_math_expr*      told    = D_NULLPTR;
        struct dj_math_expr_error error;
        enum dj_math_expr_status  status  = D_MATH_EXPR_STATUS_OK;
        std::string               said;

        for (std::size_t i = 0u; i < 3u; ++i)
        {
            if (d_math_expr_parse(text[i], size[i], D_NULLPTR, &from[i],
                                  &error) != D_MATH_EXPR_STATUS_OK)
            {
                return "no text";
            }
        }

        g_most = ( (_most < static_cast<std::size_t>(-1) - g_used)
                       ? g_used + _most
                       : _most );

        switch (_work)
        {
            case d_tests_work::parsed:
                status = d_math_expr_parse(text[0], size[0], D_NULLPTR, &made,
                                           &error);
                break;
            case d_tests_work::simplified:
                status = d_math_expr_simplify(from[0], &made, &error);
                break;
            case d_tests_work::derived:
                status = d_math_expr_derivative(from[0], "x", 2u, D_NULLPTR,
                                                &made, &error);
                break;
            case d_tests_work::antiderived:
                status = d_math_expr_antiderivative(from[0], "x", D_NULLPTR,
                                                    &made, &told, &error);
                break;
            case d_tests_work::integrated:
            default:
                status = d_math_expr_integral(from[0], "x", from[1], from[2],
                                              D_NULLPTR, &made, &told, &error);
                break;
        }

        g_most = static_cast<std::size_t>(-1);

        // an answer, or none
        if ( (status == D_MATH_EXPR_STATUS_OK) != (made != D_NULLPTR) )
        {
            said = "a status without its answer";
        }
        else if (status == D_MATH_EXPR_STATUS_NO_MEMORY)
        {
            said = ( (told == D_NULLPTR) ? "memory"
                                         : "a report without its answer" );
        }
        else
        {
            said = ( (status == D_MATH_EXPR_STATUS_OK) ? "made"
                                                       : error.message );
        }

        d_math_expr_free(told);
        d_math_expr_free(made);

        for (std::size_t i = 0u; i < 3u; ++i)
        {
            d_math_expr_free(from[i]);
        }

        return said;
    }

    // d_tests_amounts
    //   each work on each text, with every amount of memory from none, a
    // sixteenth more at a time and 40 bytes at the least, to one that does:
    // its answer with enough, or no_memory; and nothing left behind. In C++
    // under a reserve, or by the calls for C.
    void
    d_tests_amounts(
        bool        _in_c,
        std::size_t _kept
    )
    {
        const std::size_t none     = static_cast<std::size_t>(-1);
        std::string       other;
        std::size_t       short_of = 0u;

        for (std::size_t t = 0u; t < sizeof(g_texts) / sizeof(g_texts[0]); ++t)
        {
            const std::string text = g_texts[t];

            for (int w = 0; w <= 4; ++w)
            {
                const d_tests_work work = static_cast<d_tests_work>(w);
                const std::string  all  =
                    ( (_in_c) ? d_tests_in_c(work, text, none)
                              : d_tests_in_cpp(work, text, _kept, none) );
                std::size_t        left = 0u;
                bool               done = false;

                for (std::size_t most = 0u;
                     !done;
                     most += 40u + (most / 16u))
                {
                    const std::size_t used = g_used;
                    std::string       said =
                        ( (_in_c) ? d_tests_in_c(work, text, most)
                                  : d_tests_in_cpp(work, text, _kept, most) );

                    done      = (said == all);
                    short_of += ( (said == "memory") ? 1u : 0u );

                    // another answer, or one that never comes
                    if ( (!done) &&
                         ( (said != "memory") ||
                           (most > 100000000u) ) )
                    {
                        other += text + ": " + said + "; ";
                        done   = true;

                        continue;
                    }

                    std::string().swap(said);
                    left += ( (g_used == used) ? 0u : 1u );
                }

                other += ( (left == 0u) ? "" : text + ": something left; " );
            }
        }

        D_TESTS_EXPECT( (other.empty()), other.c_str());
        D_TESTS_EXPECT( (short_of > 100u),
                        "memory ran out in more than a hundred of them");

        return;
    }

    // d_tests_enough
    //   a reserve that is not needed changes nothing.
    void
    d_tests_enough()
    {
        const m::expr                given = m::parse(g_texts[0]);
        const std::string            plain = given.diff("x", 3u).str();
        const m::expr_memory_reserve kept(65536u);

        D_TESTS_EXPECT( (given.diff("x", 3u).str() == plain) &&
                        (!kept.ran_out()),
                        "with enough memory, the same answer");

        return;
    }

    // d_tests_module
    //   every part: the tables the language makes when first asked are made
    // first, with all the memory there is.
    void
    d_tests_module()
    {
        for (int w = 0; w <= 4; ++w)
        {
            for (std::size_t t = 0u;
                 t < sizeof(g_texts) / sizeof(g_texts[0]);
                 ++t)
            {
                static_cast<void>(d_tests_in_c(static_cast<d_tests_work>(w),
                                               g_texts[t],
                                               static_cast<std::size_t>(-1)));
            }
        }

        d_tests_reserve();
        d_tests_enough();
        d_tests_amounts(false, 65536u);
        d_tests_amounts(true, 0u);

        return;
    }
}  // namespace

#else

namespace
{
    // d_tests_module
    //   the language is from C++11 on, and its entry where the knob has it:
    // nothing to check.
    void
    d_tests_module()
    {
        ++g_checks;

        return;
    }
}  // namespace

#endif  // C++11, and the entry

int
main(void)
{
    d_tests_module();

    std::printf("t_expr_memory_face: %ld checks, %ld failures\n",
                g_checks,
                g_failures);

    return ( (g_failures == 0) ? 0 : 1 );
}
