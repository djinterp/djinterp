/*******************************************************************************
* djinterp [container]                              buffer_types_tests_bytes.cpp
*
*   The byte buffer: the same random calls on a buffer and on a std::vector,
* under each growth policy and each cursor policy; its own bytes appended to it;
* and values put into it and read back in order.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/buffer/buffer_types_tests_bytes.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.28
*******************************************************************************/

// std
#include <algorithm>  // std::min
#include <cstddef>    // std::size_t
#include <random>     // std::mt19937
#include <utility>    // std::move
#include <vector>     // std::vector
// djinterp
#include "buffer_types_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

namespace
{
    using bytes_type = std::vector<DByte>;

    // to_vector
    //   function: a buffer's bytes, read by its iterators.
    template<typename Buffer>
    bytes_type
    to_vector(
        const Buffer& _buffer
    )
    {
        return bytes_type(_buffer.begin(),
                          _buffer.end());
    }

    // model
    //   function: a thousand random calls under one pair of policies.
    template<typename Growth,
             typename Cursor>
    bool
    model(
        unsigned _seed
    )
    {
        using buffer_type = DByteBuffer<Growth, Cursor>;

        std::mt19937 random(_seed);
        buffer_type  buffer;
        bytes_type   bytes;

        for (int i = 0; i < 1000; ++i)
        {
            const bytes_type more(random() % 70u,
                                  static_cast<DByte>(random() % 256u));

            switch (random() % 7u)
            {
                case 0:
                {
                    buffer.append(more.data(),
                                  more.size());
                    bytes.insert(bytes.end(),
                                 more.begin(),
                                 more.end());

                    break;
                }
                case 1:
                {
                    buffer.append_fill(static_cast<DByte>(7),
                                       more.size());
                    bytes.insert(bytes.end(),
                                 more.size(),
                                 static_cast<DByte>(7));

                    break;
                }
                case 2:
                {
                    const bytes_type twice(bytes);

                    buffer.append(buffer);
                    bytes.insert(bytes.end(),
                                 twice.begin(),
                                 twice.end());

                    break;
                }
                case 3:
                {
                    buffer_type other(buffer);

                    other.push_back(static_cast<DByte>(1));
                    bytes.push_back(static_cast<DByte>(1));
                    buffer = other;

                    break;
                }
                case 4:
                {
                    buffer_type other(std::move(buffer));

                    if (buffer.size() != 0u)
                    {
                        return false;
                    }

                    buffer.swap(other);

                    break;
                }
                case 5:
                {
                    if (bytes.size() > 9000u)
                    {
                        buffer.clear();
                        bytes.clear();
                    }

                    break;
                }
                default:
                {
                    if constexpr (Cursor::has_read_cursor)
                    {
                        const std::size_t passed = buffer.advance(more.size());

                        if (passed != (std::min)(more.size(), bytes.size()))
                        {
                            return false;
                        }

                        bytes.erase(bytes.begin(),
                                    bytes.begin() +
                                    static_cast<std::ptrdiff_t>(passed));
                    }
                    else
                    {
                        buffer.reserve(buffer.size() + more.size());
                    }

                    break;
                }
            }

            if ( (buffer.size() != bytes.size()) ||
                 (to_vector(buffer) != bytes) )
            {
                return false;
            }
        }

        return true;
    }
}

/*
tests_byte_buffer_model
  Tests the following:
  - after each of a thousand random calls a buffer and a std::vector that had
    the same calls hold the same bytes, with linear, exponential and page
    growth and both cursor policies
*/
bool
tests_byte_buffer_model()
{
    return ( (model<DLinearGrowthPolicy<5u>, DWriteOnlyCursorPolicy>(1u))   &&
             (model<DLinearGrowthPolicy<5u>, DDualCursorPolicy>(2u))        &&
             (model<DExponentialGrowthPolicy, DWriteOnlyCursorPolicy>(3u))  &&
             (model<DExponentialGrowthPolicy, DDualCursorPolicy>(4u))       &&
             (model<DPageGrowthPolicy<32u>, DWriteOnlyCursorPolicy>(5u))    &&
             (model<DPageGrowthPolicy<32u>, DDualCursorPolicy>(6u))         &&
             (model<DLinearGrowthPolicy<>, DWriteOnlyCursorPolicy>(7u))     &&
             (model<DLinearGrowthPolicy<>, DDualCursorPolicy>(8u)) );
}

/*
tests_byte_buffer_own_bytes
  Tests the following:
  - a part of a buffer, appended to it while it has no room and so moves, is
    what is appended
*/
bool
tests_byte_buffer_own_bytes()
{
    DByteBuffer<> buffer;
    bytes_type    bytes;

    for (int i = 0; i < 64; ++i)
    {
        buffer.push_back(static_cast<DByte>(i));
        bytes.push_back(static_cast<DByte>(i));
    }

    for (int i = 0; i < 40; ++i)
    {
        const bytes_type part(bytes.begin() + 3,
                              bytes.begin() + 60);

        buffer.append(buffer.data() + 3,
                      57u);
        bytes.insert(bytes.end(),
                     part.begin(),
                     part.end());

        if (to_vector(buffer) != bytes)
        {
            return false;
        }
    }

    return true;
}

/*
tests_byte_buffer_values
  Tests the following:
  - values put into a stream come out of it in order, and leave it empty
  - a value that is not all there is refused, and nothing is consumed
*/
bool
tests_byte_buffer_values()
{
    DByteStream stream;

    stream.put(42).put(static_cast<short>(-7)).put(2.5);

    const auto number = stream.template get<int>();
    const auto other  = stream.template get<short>();
    const auto real   = stream.template get<double>();

    if ( (!number.m_ok)          ||
         (number.m_value != 42)  ||
         (!other.m_ok)           ||
         (other.m_value != -7)   ||
         (!real.m_ok)            ||
         (real.m_value != 2.5)   ||
         (!stream.empty()) )
    {
        return false;
    }

    stream.push_back(static_cast<DByte>(1));

    return ( (!stream.template get<double>().m_ok) &&
             (stream.size() == 1u) );
}

NS_END  // testing
NS_END  // djinterp
