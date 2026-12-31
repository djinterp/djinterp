/*******************************************************************************
* re_std [random]                                            random_internal.hpp
*
* What every part of <random> is written with:
*   Arithmetic in the widest unsigned integer the build can spell, and in two of
* them where a product needs it; the range a generator's numbers cover; how a
* seed sequence is told from a number and its words are put together; and the
* one definition of ==, !=, << and >> that every engine, adaptor and
* distribution shares.
*
*   NOTHING HERE ASKS FOR A 128-BIT TYPE OR A COMPILER'S INTRINSIC: the same
* operations run at every level and with every compiler, so that an engine's
* numbers cannot depend on either.
*
*   WHAT A CLASS GIVES TO SHARE THE OPERATORS: it derives from random_object,
* names random_access its friend, and has three members: same, which compares
* two states; write, which gives the state's numbers to a random_writer; and
* read, which takes them from a random_reader.
*
* HOW TO USE
* ----------
*   Not included by a program: the module's headers include it.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The language level config.hpp finds
* chooses what it declares.
*
*
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/random/random_internal.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WORDS
    -----
2.  A GENERATOR'S RANGE
    -------------------
3.  SEED SEQUENCES
    --------------
4.  TEXT
    ----
5.  THE OPERATORS
    -------------
*/

#ifndef RE_STD_RANDOM_INTERNAL_HPP
#define RE_STD_RANDOM_INTERNAL_HPP 1

// re_std
#include "../../config.hpp"               // RE_STD_* configuration
#include "../cstdint/cstdint.hpp"         // uint_least32_t
#include "../limits/numeric_limits.hpp"   // numeric_limits
#include "../type_traits/is_base_of.hpp"  // is_base_of
// std
#include <cstddef>  // size_t
#include <iosfwd>   // basic_ostream, basic_istream


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  WORDS
//==============================================================================

    RE_STD_LONG_LONG_DIAG_PUSH

    // random_word
    //   type: the widest unsigned integer the build can spell. Every engine's
    // arithmetic is done in it, so that a narrow type is not promoted to int.
#if RE_STD_HAS_LONG_LONG
    typedef unsigned long long random_word;
#else
    typedef unsigned long random_word;
#endif

    RE_STD_LONG_LONG_DIAG_POP

    // random_word_bits
    //   constant: the bits of random_word.
    enum { random_word_bits = static_cast<int>(sizeof(random_word) * 8u) };

    // random_double_word
    //   struct: high 2^random_word_bits + low.
    struct random_double_word
    {
        random_word high;
        random_word low;
    };

    /**
     * @brief Makes a number of so many ones.
     *
     * @param[in] _bits  how many; all of the word's or more give every one.
     * @return 2^_bits - 1.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR inline
    random_word
    random_mask(
        std::size_t _bits
    ) RE_STD_NOEXCEPT
    {
        return (_bits >= static_cast<std::size_t>(random_word_bits))
            ? ~static_cast<random_word>(0)
            : ((static_cast<random_word>(1) << _bits) - 1u);
    }

    /**
     * @brief Counts the bits a number takes.
     *
     * @param[in] _value  the number.
     * @return the least n with _value < 2^n: 0 for 0.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14 inline
    int
    random_bit_width(
        random_word _value
    ) RE_STD_NOEXCEPT
    {
        // written out, and not a loop, for compilers to fold to a constant
        int bits = 0;

        // two halves: a shift by a word's own width is undefined
        if (((_value >> 16) >> 16) != 0u)
        {
            _value  = (_value >> 16) >> 16;
            bits   += 32;
        }

        if ((_value >> 16) != 0u)
        {
            _value >>= 16;
            bits    += 16;
        }

        if ((_value >> 8) != 0u)
        {
            _value >>= 8;
            bits    += 8;
        }

        if ((_value >> 4) != 0u)
        {
            _value >>= 4;
            bits    += 4;
        }

        if ((_value >> 2) != 0u)
        {
            _value >>= 2;
            bits    += 2;
        }

        // what is left is 0, 1, 2 or 3
        return bits + static_cast<int>((_value + 1u) / 2u) +
               ((_value == 2u) ? 1 : 0);
    }

    /**
     * @brief Multiplies two words exactly.
     *
     * @param[in] _a  a factor.
     * @param[in] _b  the other.
     * @return _a times _b, in two words.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14 inline
    random_double_word
    random_multiply(
        random_word _a,
        random_word _b
    ) RE_STD_NOEXCEPT
    {
        const int         half   = random_word_bits / 2;
        const random_word mask   = random_mask(static_cast<std::size_t>(half));
        const random_word a_low  = _a & mask;
        const random_word a_high = _a >> half;
        const random_word b_low  = _b & mask;
        const random_word b_high = _b >> half;
        const random_word bottom = a_low * b_low;
        // neither sum overflows: (2^h - 1)^2 + 2 (2^h - 1) is 2^2h - 1
        const random_word middle = (a_high * b_low) + (bottom >> half);
        const random_word other  = (a_low * b_high) + (middle & mask);
        random_double_word result = { 0u, 0u };

        result.high = (a_high * b_high) + (middle >> half) + (other >> half);
        result.low  = (other << half) | (bottom & mask);

        return result;
    }

    /**
     * @brief Divides two words by one, by long division.
     *
     * @param[in]  _value      the number; its high word is below _divisor.
     * @param[in]  _divisor    what to divide by; not 0.
     * @param[out] _remainder  what is left.
     * @return the quotient.
     */
    RE_STD_CONSTEXPR_CPP14 inline
    random_word
    random_divide(
        random_double_word _value,
        random_word        _divisor,
        random_word&       _remainder
    ) RE_STD_NOEXCEPT
    {
        const random_word top      = static_cast<random_word>(1)
                                         << (random_word_bits - 1);
        random_word       rest     = _value.high;
        random_word       digits   = _value.low;
        random_word       quotient = 0u;

        for (int i = 0; i < random_word_bits; ++i)
        {
            // a bit shifted out of rest is worth more than the divisor
            const bool over = ((rest & top) != 0u);

            rest       = (rest << 1) | ((digits & top) != 0u ? 1u : 0u);
            digits   <<= 1;
            quotient <<= 1;

            if ( (over) ||
                 (rest >= _divisor) )
            {
                rest     -= _divisor;
                quotient |= 1u;
            }
        }

        _remainder = rest;

        return quotient;
    }

    /**
     * @brief Computes _a _x + _c to a modulus, exactly.
     *
     * @param[in] _a        the factor.
     * @param[in] _x        the other; both below _modulus.
     * @param[in] _c        what to add; below _modulus.
     * @param[in] _modulus  the modulus; 0 for 2^random_word_bits.
     * @return the remainder.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14 inline
    random_word
    random_modular(
        random_word _a,
        random_word _x,
        random_word _c,
        random_word _modulus
    ) RE_STD_NOEXCEPT
    {
        if (_modulus == 0u)
        {
            return (_a * _x) + _c;
        }

        // no overflow: both the product and the sum are one word
        if ( (_a == 0u) ||
             (_x <= ((~static_cast<random_word>(0) - _c) / _a)) )
        {
            return ((_a * _x) + _c) % _modulus;
        }

        {
            random_double_word product = random_multiply(_a, _x);
            random_word        rest    = 0u;

            product.low += _c;

            if (product.low < _c)
            {
                ++product.high;
            }

            random_divide(product, _modulus, rest);

            return rest;
        }
    }

    // random_integer_type
    //   trait: what is asked of an integer type that may be given.
    template<typename IntType>
    struct random_integer_type
    {
        // value
        //   constant: it is one.
        static const bool value = true;

        // is_unsigned
        //   constant: whether it has no number below 0.
        static const bool is_unsigned =
            (static_cast<IntType>(0) < static_cast<IntType>(-1));

        // digits
        //   constant: the bits of its largest number.
        static const int digits =
            static_cast<int>(sizeof(IntType) * 8u) - (is_unsigned ? 0 : 1);

        /**
         * @brief Finds the type's largest number.
         *
         * @return it.
         */
        RE_STD_NODISCARD
        static RE_STD_CONSTEXPR
        IntType
        largest() RE_STD_NOEXCEPT
        {
            return static_cast<IntType>(
                random_mask(static_cast<std::size_t>(digits)));
        }
    };

    // random_integer
    //   trait: true for the types the standard lets an engine or an integer
    // distribution give, short to long long and their unsigned ones, and none
    // other: no character, no bool. re_std's is_integral and numeric_limits
    // know long long from C++11; here it is known wherever the build has it.
    template<typename IntType>
    struct random_integer
    {
        // value, is_unsigned
        //   constants: it is none of them.
        static const bool value       = false;
        static const bool is_unsigned = false;
    };

    // random_integer<short>
    //   trait: true for short.
    template<>
    struct random_integer<short>
        : random_integer_type<short>
    {};

    // random_integer<unsigned short>
    //   trait: true for unsigned short.
    template<>
    struct random_integer<unsigned short>
        : random_integer_type<unsigned short>
    {};

    // random_integer<int>
    //   trait: true for int.
    template<>
    struct random_integer<int>
        : random_integer_type<int>
    {};

    // random_integer<unsigned int>
    //   trait: true for unsigned int.
    template<>
    struct random_integer<unsigned int>
        : random_integer_type<unsigned int>
    {};

    // random_integer<long>
    //   trait: true for long.
    template<>
    struct random_integer<long>
        : random_integer_type<long>
    {};

    // random_integer<unsigned long>
    //   trait: true for unsigned long.
    template<>
    struct random_integer<unsigned long>
        : random_integer_type<unsigned long>
    {};

#if RE_STD_HAS_LONG_LONG

    RE_STD_LONG_LONG_DIAG_PUSH

    // random_integer<long long>
    //   trait: true for long long.
    template<>
    struct random_integer<long long>
        : random_integer_type<long long>
    {};

    // random_integer<unsigned long long>
    //   trait: true for unsigned long long.
    template<>
    struct random_integer<unsigned long long>
        : random_integer_type<unsigned long long>
    {};

    RE_STD_LONG_LONG_DIAG_POP

#endif  // RE_STD_HAS_LONG_LONG


//==============================================================================
// 2.  A GENERATOR'S RANGE
//==============================================================================

    /**
     * @brief Finds the largest number a generator gives, counted from its
     *        least.
     *
     * @return max() - min().
     */
    template<typename Generator>
    RE_STD_NODISCARD RE_STD_CONSTEXPR
    random_word
    random_span() RE_STD_NOEXCEPT
    {
        return static_cast<random_word>((Generator::max)()) -
               static_cast<random_word>((Generator::min)());
    }

    /**
     * @brief Draws a number counted from a generator's least.
     *
     * @param[in,out] _generator  the generator.
     * @return a number from 0 to random_span.
     */
    template<typename Generator>
    RE_STD_CONSTEXPR_CPP14
    random_word
    random_draw(
        Generator& _generator
    )
    {
        return static_cast<random_word>(_generator()) -
               static_cast<random_word>((Generator::min)());
    }

    /**
     * @brief Draws a number from 0 to _top, each as likely as another.
     *
     * @note    Where a generator's numbers fill a power of two, a draw is
     *          scaled by a product, whose low word says when to draw again
     *          (D. Lemire, "Fast random integer generation in an interval",
     *          2019); otherwise the range is cut into equal pieces and what is
     *          past the last is drawn again. A range wider than the
     *          generator's takes several draws, digits to its base.
     *
     * @param[in,out] _generator  the generator.
     * @param[in]     _top        the largest number wanted.
     * @return the number.
     */
    template<typename Generator>
    RE_STD_CONSTEXPR_CPP14
    random_word
    random_below(
        Generator&  _generator,
        random_word _top
    )
    {
        const random_word span  = random_span<Generator>();
        const random_word every = ~static_cast<random_word>(0);

        if (_top == 0u)
        {
            return 0u;
        }

        if (span == _top)
        {
            return random_draw(_generator);
        }

        if (span < _top)
        {
            // the number's last digit, to the base span + 1, and the rest
            for (;;)
            {
                const random_word rest =
                    (span + 1u) * random_below(_generator, _top / (span + 1u));
                const random_word last = random_draw(_generator);

                if ( (rest <= _top) &&
                     (last <= (_top - rest)) )
                {
                    return rest + last;
                }
            }
        }

        {
            const random_word count = _top + 1u;
            const random_word word  = random_mask(32u);

            // 32 bits a draw, and a product of two such in one word
            if ( (span == word) &&
                 (word != every) )
            {
                random_word product = random_draw(_generator) * count;

                if ((product & word) < count)
                {
                    const random_word enough = ((word + 1u) - count) % count;

                    while ((product & word) < enough)
                    {
                        product = random_draw(_generator) * count;
                    }
                }

                // two halves: this is compiled where a word has 32 bits too
                return (product >> 16) >> 16;
            }

            // a whole word a draw, and a product in two
            if (span == every)
            {
                random_double_word product =
                    random_multiply(random_draw(_generator), count);

                if (product.low < count)
                {
                    const random_word enough = (0u - count) % count;

                    while (product.low < enough)
                    {
                        product =
                            random_multiply(random_draw(_generator), count);
                    }
                }

                return product.high;
            }

            {
                const random_word piece = (span + 1u) / count;
                const random_word past  = piece * count;
                random_word       draw  = random_draw(_generator);

                while (draw >= past)
                {
                    draw = random_draw(_generator);
                }

                return draw / piece;
            }
        }
    }


//==============================================================================
// 3.  SEED SEQUENCES
//==============================================================================

    // random_converts
    //   trait: true if a From converts to a To without a cast. re_std's
    // is_convertible asks the same and needs C++11.
    template<typename From,
             typename To>
    struct random_converts
    {
        // yes, no
        //   types: told apart by their sizes.
        typedef char yes;
        struct no { char m_unused[2]; };

        static yes  test(To);
        static no   test(...);
        static From make();

        // value
        //   constant: whether test took it as a To.
        static const bool value = (sizeof(test(make())) == sizeof(yes));
    };

    // random_seeds
    //   trait: true if a Sequence passed to an Engine's constructor or its seed
    // is a seed sequence: not a number, not an Engine to copy, and not the Base
    // an adaptor is made from.
    template<typename Sequence,
             typename Engine,
             typename Result,
             typename Base = Engine>
    struct random_seeds
    {
        // value
        //   constant: whether it is.
        static const bool value =
            ( (!random_converts<Sequence&, Result>::value)  &&
              (!is_base_of<Engine, Sequence>::value)        &&
              (!is_base_of<Base, Sequence>::value) );
    };

    /**
     * @brief Puts a number together from the 32-bit words of a seed sequence.
     *
     * @param[in] _words  the words, the least significant first.
     * @param[in] _count  how many; what a random_word cannot hold is dropped.
     * @return the number.
     */
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14 inline
    random_word
    random_join(
        const uint_least32_t* _words,
        int                   _count
    ) RE_STD_NOEXCEPT
    {
        random_word value = 0u;

        for (int i = _count - 1; i >= 0; --i)
        {
            // two halves: a shift by a word's own width is undefined
            value = ((value << 16) << 16) |
                    (static_cast<random_word>(_words[i]) & random_mask(32u));
        }

        return value;
    }


//==============================================================================
// 4.  TEXT
//==============================================================================

    // random_writer
    //   class: writes numbers to a stream, a space between each two, in decimal
    // and with every digit a floating-point one needs to be read back, and puts
    // the stream's format back when it goes.
    template<typename CharT,
             typename Traits>
    class random_writer
    {
        // stream_type
        //   type: the stream.
        typedef std::basic_ostream<CharT, Traits> stream_type;

        stream_type&                         m_stream;
        const typename stream_type::fmtflags m_flags;
        const CharT                          m_fill;
        const int                            m_precision;
        bool                                 m_first;

        random_writer(const random_writer&);
        random_writer& operator=(const random_writer&);

    public:
        /**
         * @brief Takes a stream and sets its format.
         *
         * @param[in,out] _stream  the stream.
         */
        explicit
        random_writer(
            stream_type& _stream
        )
            : m_stream(_stream),
              m_flags(_stream.flags()),
              m_fill(_stream.fill()),
              m_precision(static_cast<int>(_stream.precision())),
              m_first(true)
        {
            m_stream.flags(stream_type::dec | stream_type::left);
            m_stream.fill(m_stream.widen(' '));
        }

        /**
         * @brief Puts the stream's format back.
         */
        ~random_writer()
        {
            m_stream.flags(m_flags);
            m_stream.fill(m_fill);
            m_stream.precision(m_precision);
        }

        /**
         * @brief Writes one number.
         *
         * @param[in] _value  the number.
         */
        template<typename Number>
        void
        put(
            Number _value
        )
        {
            if (!m_first)
            {
                m_stream << m_stream.widen(' ');
            }

            m_first = false;

            // 0 for an integer
            if (numeric_limits<Number>::max_digits10 > 0)
            {
                m_stream.precision(numeric_limits<Number>::max_digits10);
            }

            m_stream << _value;

            return;
        }
    };

    // random_reader
    //   class: reads numbers from a stream, spaces between them skipped, and
    // puts the stream's format back when it goes.
    template<typename CharT,
             typename Traits>
    class random_reader
    {
        // stream_type
        //   type: the stream.
        typedef std::basic_istream<CharT, Traits> stream_type;

        stream_type&                         m_stream;
        const typename stream_type::fmtflags m_flags;

        random_reader(const random_reader&);
        random_reader& operator=(const random_reader&);

    public:
        /**
         * @brief Takes a stream and sets its format.
         *
         * @param[in,out] _stream  the stream.
         */
        explicit
        random_reader(
            stream_type& _stream
        )
            : m_stream(_stream),
              m_flags(_stream.flags())
        {
            m_stream.flags(stream_type::dec | stream_type::skipws);
        }

        /**
         * @brief Puts the stream's format back.
         */
        ~random_reader()
        {
            m_stream.flags(m_flags);
        }

        /**
         * @brief Reads one number.
         *
         * @param[out] _value  the number; unspecified where there was none.
         * @return true if there was one.
         */
        template<typename Number>
        bool
        get(
            Number& _value
        )
        {
            m_stream >> _value;

            return !m_stream.fail();
        }

        /**
         * @brief Marks what was read as no state of the object asked for.
         */
        void
        refuse()
        {
            m_stream.setstate(stream_type::failbit);

            return;
        }
    };


//==============================================================================
// 5.  THE OPERATORS
//==============================================================================

    // random_object
    //   class: what an engine, an adaptor, a distribution or its parameters
    // derive from, to have the four operators below.
    template<typename Object>
    class random_object
    {};

    // random_access
    //   struct: the one friend such a class names: it alone calls same, write
    // and read.
    struct random_access
    {
        /**
         * @brief Compares two states.
         *
         * @param[in] _a  an object.
         * @param[in] _b  another.
         * @return true if they are the same.
         */
        template<typename Object>
        static RE_STD_CONSTEXPR_CPP14
        bool
        same(
            const Object& _a,
            const Object& _b
        )
        {
            return _a.same(_b);
        }

        /**
         * @brief Writes a state.
         *
         * @param[in,out] _writer  where to.
         * @param[in]     _object  the object.
         */
        template<typename Object,
                 typename Writer>
        static
        void
        write(
            Writer&       _writer,
            const Object& _object
        )
        {
            _object.write(_writer);

            return;
        }

        /**
         * @brief Reads a state.
         *
         * @param[in,out] _reader  where from.
         * @param[in,out] _object  the object.
         * @return true if all of it was there.
         */
        template<typename Object,
                 typename Reader>
        static
        bool
        read(
            Reader& _reader,
            Object& _object
        )
        {
            return _object.read(_reader);
        }
    };

    /**
     * @brief Tells if two objects are in the same state, and so will give the
     *        same numbers.
     *
     * @param[in] _a  an object.
     * @param[in] _b  another.
     * @return true if they are.
     */
    template<typename Object>
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
    bool
    operator==(
        const random_object<Object>& _a,
        const random_object<Object>& _b
    )
    {
        return random_access::same(static_cast<const Object&>(_a),
                                   static_cast<const Object&>(_b));
    }

    /**
     * @brief Tells if two objects are in different states.
     *
     * @param[in] _a  an object.
     * @param[in] _b  another.
     * @return true if they are.
     */
    template<typename Object>
    RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
    bool
    operator!=(
        const random_object<Object>& _a,
        const random_object<Object>& _b
    )
    {
        return !(_a == _b);
    }

    /**
     * @brief Writes an object's state, in decimal numbers and spaces.
     *
     * @param[in,out] _stream  the stream; its format is left as it was.
     * @param[in]     _object  the object.
     * @return _stream.
     */
    template<typename CharT,
             typename Traits,
             typename Object>
    std::basic_ostream<CharT, Traits>&
    operator<<(
        std::basic_ostream<CharT, Traits>& _stream,
        const random_object<Object>&       _object
    )
    {
        random_writer<CharT, Traits> writer(_stream);

        random_access::write(writer, static_cast<const Object&>(_object));

        return _stream;
    }

    /**
     * @brief Reads an object's state, as << wrote it.
     *
     * @note    Where the text is no such state, the stream's failbit is set and
     *          the object is left as it was.
     *
     * @param[in,out] _stream  the stream; its format is left as it was.
     * @param[in,out] _object  the object.
     * @return _stream.
     */
    template<typename CharT,
             typename Traits,
             typename Object>
    std::basic_istream<CharT, Traits>&
    operator>>(
        std::basic_istream<CharT, Traits>& _stream,
        random_object<Object>&             _object
    )
    {
        random_reader<CharT, Traits> reader(_stream);
        Object                       found(static_cast<Object&>(_object));

        if (random_access::read(reader, found))
        {
            static_cast<Object&>(_object) = found;
        }

        return _stream;
    }

}  // internal

}  // re_std


#endif  // RE_STD_RANDOM_INTERNAL_HPP
