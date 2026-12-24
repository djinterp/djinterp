/*******************************************************************************
* djinterp [re_std]                                          streambuf_tests.cpp
*
*   re_std::basic_streambuf against std::basic_streambuf: one buffer, written
* once over whichever base it is given, run through the same random calls on
* each, the same results and the same text wanted. In DTest's C face, so that
* it runs at each level the header has code for.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/re_std/cpp/streambuf/streambuf_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
// std
#include <algorithm>  // std::min
#include <cstddef>    // std::size_t
#include <random>     // std::mt19937
#include <streambuf>  // std::basic_streambuf
#include <string>     // std::basic_string, std::to_string
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/streambuf/basic_streambuf.hpp"


NS_DJINTERP
NS_TESTING

namespace
{
    // DPagedBuffer
    //   fixture: a stream buffer over a text read a few characters at a time,
    // writing through an area as small, so that every call meets an end.
    template<typename Base>
    class DPagedBuffer : public Base
    {
    public:
        using char_type   = typename Base::char_type;
        using int_type    = typename Base::int_type;
        using traits_type = typename Base::traits_type;
        using text_type   = std::basic_string<char_type>;

        explicit DPagedBuffer(
            const text_type& _source
        )
            : m_source(_source),
              m_next(0u),
              m_written(),
              m_in(),
              m_out()
        {
            this->setp(m_out, m_out + room);
        }

        // everything written so far
        text_type written()
        {
            (void)this->pubsync();

            return m_written;
        }

    protected:
        int_type underflow() override
        {
            const std::size_t left = m_source.size() - m_next;
            const std::size_t page = (std::min)(left, room);

            if (page == 0u)
            {
                return traits_type::eof();
            }

            for (std::size_t i = 0u; i < page; ++i)
            {
                m_in[i] = m_source[m_next + i];
            }

            m_next += page;
            this->setg(m_in, m_in, m_in + page);

            return traits_type::to_int_type(m_in[0]);
        }

        int_type overflow(
            int_type _c = traits_type::eof()
        ) override
        {
            (void)sync();

            if (!traits_type::eq_int_type(_c, traits_type::eof()))
            {
                *this->pptr() = traits_type::to_char_type(_c);
                this->pbump(1);
            }

            return traits_type::not_eof(_c);
        }

        int sync() override
        {
            m_written.append(this->pbase(), this->pptr());
            this->setp(m_out, m_out + room);

            return 0;
        }

    private:
        static constexpr std::size_t room = 5u;

        text_type   m_source;
        std::size_t m_next;
        text_type   m_written;
        char_type   m_in[5];
        char_type   m_out[5];
    };

    template<typename Base>
    constexpr std::size_t DPagedBuffer<Base>::room;

    // script
    //   function: a thousand random calls on a buffer, and what they gave.
    template<typename Base>
    std::string
    script(
        unsigned int _seed
    )
    {
        using char_type   = typename Base::char_type;
        using traits_type = typename Base::traits_type;
        using text_type   = std::basic_string<char_type>;

        std::mt19937 random(_seed);
        text_type    source;
        std::string  log;

        for (int i = 0; i < 400; ++i)
        {
            // the last of them reads as the end where it is taken for a number
            source += static_cast<char_type>((i % 7 == 6) ? 0xff : 'a' + i % 7);
        }

        DPagedBuffer<Base> buffer(source);

        const auto read = [&log](typename Base::int_type _value)
        {
            log += traits_type::eq_int_type(_value, traits_type::eof())
                   ? std::string("end")
                   : std::to_string(static_cast<long>(_value));
            log += ' ';
        };

        for (int i = 0; i < 1000; ++i)
        {
            const std::size_t count   = random() % 12u;
            char_type         room[16] = {};

            switch (random() % 9u)
            {
                case 0u:
                    read(buffer.sgetc());
                    break;
                case 1u:
                    read(buffer.sbumpc());
                    break;
                case 2u:
                    read(buffer.snextc());
                    break;
                case 3u:
                    log += std::to_string(static_cast<long>(
                        buffer.sgetn(room, static_cast<int>(count))));
                    for (const char_type c : room)
                    {
                        read(traits_type::to_int_type(c));
                    }
                    break;
                case 4u:
                    read(buffer.sputc(static_cast<char_type>('A' + count)));
                    break;
                case 5u:
                    log += std::to_string(static_cast<long>(
                        buffer.sputn(source.data() + count,
                                     static_cast<int>(count))));
                    break;
                case 6u:
                    read(buffer.sungetc());
                    break;
                case 7u:
                    read(buffer.sputbackc(static_cast<char_type>('a' + count)));
                    break;
                default:
                    log += std::to_string(static_cast<long>(
                        buffer.in_avail()));
                    break;
            }
        }

        for (const char_type c : buffer.written())
        {
            read(traits_type::to_int_type(c));
        }

        return log;
    }
}

/*
tests_streambuf_scripts
  Tests the following:
  - two hundred scripts of a thousand calls give the same on both, of char and
    of wchar_t
*/
bool
tests_streambuf_scripts()
{
    for (unsigned int seed = 0u; seed < 100u; ++seed)
    {
        D_TEST_REQUIRE(script<re_std::basic_streambuf<char> >(seed) ==
                       script<std::basic_streambuf<char> >(seed));
        D_TEST_REQUIRE(script<re_std::basic_streambuf<wchar_t> >(seed) ==
                       script<std::basic_streambuf<wchar_t> >(seed));
    }

    return true;
}

/*
tests_streambuf_types
  Tests the following:
  - the traits name an offset, a position and a state, and a position keeps an
    offset
*/
bool
tests_streambuf_types()
{
    using traits_type = re_std::char_traits<char>;

    traits_type::pos_type at(static_cast<traits_type::off_type>(7));

    at += 5;

    D_TEST_REQUIRE(static_cast<traits_type::off_type>(at) == 12);

    traits_type::state_type state = traits_type::state_type();

    at.state(state);
    D_TEST_REQUIRE(static_cast<traits_type::off_type>(at) == 12);

    return true;
}

NS_END  // testing
NS_END  // djinterp

int
main(
    int   _argc,
    char* _argv[]
)
{
    using namespace ::djinterp::testing;

    static const struct dj_test_case_spec ROWS[] =
    {
        D_TEST_CASE(tests_streambuf_scripts,
                    "random calls on one buffer over each base"),
        D_TEST_CASE(tests_streambuf_types,
                    "the traits' offset, position and state")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "streambuf",
          "re_std::basic_streambuf against std's",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "streambuf",
        "a stream's buffer, as std's",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std::basic_streambuf",
                              modules,
                              1);
}
