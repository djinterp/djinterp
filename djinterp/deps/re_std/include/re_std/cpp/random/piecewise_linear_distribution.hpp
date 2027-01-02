/*******************************************************************************
* re_std [random]                              piecewise_linear_distribution.hpp
*
* The class template piecewise_linear_distribution:
*   Numbers over intervals side by side, whose density runs straight from one
* bound's weight to the next's: a curve drawn from by its points.
*
*   THE PLACE IN AN INTERVAL is where the area under its line reaches a second
* draw, found in a form that loses nothing where the line is nearly level.
*
* HOW TO USE
* ----------
*   Include this header for re_std::piecewise_linear_distribution, part of
* re_std's <random>.
*
*     const double bounds[3]  = { 0.0, 1.0, 2.0 };
*     const double weights[3] = { 0.0, 1.0, 0.0 };
*
*     re_std::piecewise_linear_distribution<double> tent(
*         bounds, bounds + 3, weights);
*
*     tent(engine);    // near 1 more often than near 0 or 2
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
* path:      /include/re_std/cpp/random/piecewise_linear_distribution.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_RANDOM_PIECEWISE_LINEAR_DISTRIBUTION_HPP
#define RE_STD_RANDOM_PIECEWISE_LINEAR_DISTRIBUTION_HPP 1

// re_std
#include "../../config.hpp"                      // RE_STD_* configuration
#include "../cmath/power.hpp"                    // sqrt
#include "../type_traits/is_floating_point.hpp"  // is_floating_point
#include "../vector/vector.hpp"                  // vector
#include "../vector/vector_compare.hpp"          // == of two vectors
#include "./distribution_internal.hpp"           // random_distribution
#include "./weights_internal.hpp"                // random_weights
// std
#include <cstddef>  // size_t
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    #include <initializer_list>  // initializer_list
#endif


namespace re_std
{

// piecewise_linear_distribution
//   class: defined below; named by its parameters.
template<typename RealType = double>
class piecewise_linear_distribution;

namespace internal
{

    // piecewise_linear_parameters
    //   class: piecewise_linear_distribution's parameters.
    template<typename RealType>
    class piecewise_linear_parameters
        : public random_object<piecewise_linear_parameters<RealType> >
    {
        friend struct random_access;

    public:
        // distribution_type
        //   type: the distribution they are of.
        typedef piecewise_linear_distribution<RealType> distribution_type;

        /**
         * @brief Takes one interval, from 0 to 1, of an even density.
         */
        piecewise_linear_parameters()
            : m_bounds(),
              m_densities(),
              m_weights()
        {
            plain();
        }

        /**
         * @brief Takes a range's bounds and their weights.
         *
         * @param[in] _first   the first bound; each is above the one before.
         * @param[in] _last    one past the last; fewer than two give the one
         *                     interval from 0 to 1.
         * @param[in] _weight  the first weight, of a bound each; each is 0
         *                     or more, and not all 0.
         */
        template<typename BoundIt,
                 typename WeightIt>
        piecewise_linear_parameters(
            BoundIt  _first,
            BoundIt  _last,
            WeightIt _weight
        )
            : m_bounds(_first, _last),
              m_densities(),
              m_weights()
        {
            if (m_bounds.size() < 2u)
            {
                plain();

                return;
            }

            for (std::size_t i = 0u; i < m_bounds.size(); ++i)
            {
                m_densities.push_back(static_cast<RealType>(*_weight));
                ++_weight;
            }

            settle();
        }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

        /**
         * @brief Takes a list's bounds and a function's values as weights.
         *
         * @param[in] _bounds    the bounds, as above.
         * @param[in] _function  the function, asked for each bound.
         */
        template<typename Function>
        piecewise_linear_parameters(
            std::initializer_list<RealType> _bounds,
            Function                        _function
        )
            : m_bounds(_bounds.begin(), _bounds.end()),
              m_densities(),
              m_weights()
        {
            if (m_bounds.size() < 2u)
            {
                plain();

                return;
            }

            ask(_function);
            settle();
        }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

        /**
         * @brief Takes equal intervals and a function's values as weights.
         *
         * @param[in] _count     how many intervals; 0 counts as 1.
         * @param[in] _least     the first bound.
         * @param[in] _most      the last; above _least.
         * @param[in] _function  the function, asked for each bound.
         */
        template<typename Function>
        piecewise_linear_parameters(
            std::size_t _count,
            RealType    _least,
            RealType    _most,
            Function    _function
        )
            : m_bounds(),
              m_densities(),
              m_weights()
        {
            const std::size_t count = (_count == 0u) ? 1u : _count;
            const RealType    step  =
                (_most - _least) / static_cast<RealType>(count);

            for (std::size_t i = 0u; i < count; ++i)
            {
                m_bounds.push_back(_least + (static_cast<RealType>(i) * step));
            }

            m_bounds.push_back(_most);
            ask(_function);
            settle();
        }

        /**
         * @brief Gets the bounds.
         *
         * @return them, one more than there are intervals.
         */
        RE_STD_NODISCARD
        vector<RealType>
        intervals() const
        {
            return m_bounds;
        }

        /**
         * @brief Gets the densities.
         *
         * @return one a bound; the area under the lines between them is 1.
         */
        RE_STD_NODISCARD
        vector<RealType>
        densities() const
        {
            return m_densities;
        }

        /**
         * @brief Gets the first bound.
         *
         * @return it.
         */
        RE_STD_NODISCARD
        RealType
        least() const
        {
            return m_bounds.front();
        }

        /**
         * @brief Gets the last bound.
         *
         * @return it.
         */
        RE_STD_NODISCARD
        RealType
        most() const
        {
            return m_bounds.back();
        }

        /**
         * @brief Finds the number two in [0, 1) fall to.
         *
         * @param[in] _which  the one that picks the interval.
         * @param[in] _where  the one that picks the place in it.
         * @return the number; the interval's upper bound where it rounds to it.
         */
        RE_STD_NODISCARD
        RealType
        place(
            RealType _which,
            RealType _where
        ) const
        {
            const std::size_t i     = m_weights.pick(_which);
            const RealType    width = m_bounds[i + 1u] - m_bounds[i];
            const RealType    from  = m_densities[i];
            const RealType    to    = m_densities[i + 1u];
            // the area from t to 0 is that to 1 times _where: t's quadratic, by
            // the form of its root that subtracts nothing
            const RealType    root  = re_std::sqrt(
                ((from * from) * (static_cast<RealType>(1) - _where)) +
                ((to * to) * _where));

            // a line that starts at 0, at its start
            if (!((from + root) > static_cast<RealType>(0)))
            {
                return m_bounds[i];
            }

            return m_bounds[i] +
                   (width * (((from + to) * _where) / (from + root)));
        }

        /**
         * @brief Tells if a number is at the upper bound of an interval, or
         *        past it.
         *
         * @param[in] _which  the number in [0, 1) that picked the interval.
         * @param[in] _value  the number.
         * @return true if it is.
         */
        RE_STD_NODISCARD
        bool
        reaches(
            RealType _which,
            RealType _value
        ) const
        {
            return !(_value < m_bounds[m_weights.pick(_which) + 1u]);
        }

    private:
        vector<RealType>         m_bounds;
        vector<RealType>         m_densities;
        random_weights<RealType> m_weights;

        /**
         * @brief Takes one interval, from 0 to 1, of an even density.
         */
        void
        plain()
        {
            m_bounds.assign(1u, static_cast<RealType>(0));
            m_bounds.push_back(static_cast<RealType>(1));
            m_densities.assign(2u, static_cast<RealType>(1));
            m_weights = random_weights<RealType>();

            return;
        }

        /**
         * @brief Asks a function for the weights.
         *
         * @param[in] _function  the function.
         */
        template<typename Function>
        void
        ask(
            Function _function
        )
        {
            for (std::size_t i = 0u; i < m_bounds.size(); ++i)
            {
                m_densities.push_back(static_cast<RealType>(
                    _function(m_bounds[i])));
            }

            return;
        }

        /**
         * @brief Makes the chance of each interval, by its density.
         *
         * @return the chances, not scaled.
         */
        vector<RealType>
        chances() const
        {
            vector<RealType> result;

            for (std::size_t i = 0u; (i + 1u) < m_bounds.size(); ++i)
            {
                result.push_back(((m_densities[i] + m_densities[i + 1u]) /
                                  static_cast<RealType>(2)) *
                                 (m_bounds[i + 1u] - m_bounds[i]));
            }

            return result;
        }

        /**
         * @brief Turns the weights taken into densities.
         */
        void
        settle()
        {
            // the area under the lines is made 1
            const RealType area = m_weights.scale(chances());

            for (std::size_t i = 0u; i < m_densities.size(); ++i)
            {
                m_densities[i] /= area;
            }

            return;
        }

        /**
         * @brief Compares two of them.
         *
         * @param[in] _other  the other.
         * @return true if they are the same.
         */
        bool
        same(
            const piecewise_linear_parameters& _other
        ) const
        {
            return ( (m_bounds == _other.m_bounds) &&
                     (m_densities == _other.m_densities) );
        }

        /**
         * @brief Writes the intervals' number, the bounds and the densities.
         *
         * @param[in,out] _writer  where to.
         */
        template<typename Writer>
        void
        write(
            Writer& _writer
        ) const
        {
            _writer.put(m_bounds.size() - 1u);

            for (std::size_t i = 0u; i < m_bounds.size(); ++i)
            {
                _writer.put(m_bounds[i]);
            }

            for (std::size_t i = 0u; i < m_densities.size(); ++i)
            {
                _writer.put(m_densities[i]);
            }

            return;
        }

        /**
         * @brief Reads them.
         *
         * @param[in,out] _reader  where from.
         * @return true if they were there.
         */
        template<typename Reader>
        bool
        read(
            Reader& _reader
        )
        {
            std::size_t size = 0u;

            if (!_reader.get(size))
            {
                return false;
            }

            // no interval at all is no distribution
            if (size == 0u)
            {
                _reader.refuse();

                return false;
            }

            m_bounds.clear();
            m_densities.clear();

            for (std::size_t i = 0u; i < (size + 1u); ++i)
            {
                if (!take(_reader, m_bounds))
                {
                    return false;
                }
            }

            for (std::size_t i = 0u; i < m_bounds.size(); ++i)
            {
                if (!take(_reader, m_densities))
                {
                    return false;
                }
            }

            m_weights.scale(chances());

            return true;
        }

        /**
         * @brief Reads one number to the end of a vector.
         *
         * @param[in,out] _reader  where from.
         * @param[in,out] _values  the vector.
         * @return true if it was there.
         */
        template<typename Reader>
        static
        bool
        take(
            Reader&           _reader,
            vector<RealType>& _values
        )
        {
            RealType value = static_cast<RealType>(0);

            if (!_reader.get(value))
            {
                return false;
            }

            _values.push_back(value);

            return true;
        }
    };

}  // internal

// piecewise_linear_distribution
//   class: along a line within each of some intervals.
template<typename RealType>
class piecewise_linear_distribution
    : public internal::random_distribution<
          piecewise_linear_distribution<RealType>,
          internal::piecewise_linear_parameters<RealType>,
          RealType>
{
    RE_STD_STATIC_ASSERT(is_floating_point<RealType>::value,
                         "the type is a floating-point one");

    // base_type
    //   type: the class with the members every distribution has.
    typedef internal::random_distribution<
        piecewise_linear_distribution<RealType>,
        internal::piecewise_linear_parameters<RealType>,
        RealType> base_type;

public:
    // result_type
    //   type: what a draw gives.
    typedef RealType result_type;

    // param_type
    //   type: the parameters.
    typedef internal::piecewise_linear_parameters<RealType> param_type;

    // operator()
    //   function: a draw with the parameters the distribution has.
    using base_type::operator();

    /**
     * @brief Makes a distribution of one interval, from 0 to 1, even over it.
     */
    piecewise_linear_distribution()
        : base_type(param_type())
    {}

    /**
     * @brief Makes a distribution of a range's bounds and their weights.
     *
     * @param[in] _first   the first bound; each is above the one before.
     * @param[in] _last    one past the last; fewer than two give the one
     *                     interval from 0 to 1.
     * @param[in] _weight  the first weight, of a bound each; each is 0 or
     *                     more, and not all 0.
     */
    template<typename BoundIt,
             typename WeightIt>
    piecewise_linear_distribution(
        BoundIt  _first,
        BoundIt  _last,
        WeightIt _weight
    )
        : base_type(param_type(_first, _last, _weight))
    {}

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes a distribution of a list's bounds and a function's values.
     *
     * @param[in] _bounds    the bounds, as above.
     * @param[in] _function  the function, asked for each bound.
     */
    template<typename Function>
    piecewise_linear_distribution(
        std::initializer_list<RealType> _bounds,
        Function                        _function
    )
        : base_type(param_type(_bounds, _function))
    {}

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes a distribution of equal intervals and a function's values.
     *
     * @param[in] _count     how many intervals; 0 counts as 1.
     * @param[in] _least     the first bound.
     * @param[in] _most      the last; above _least.
     * @param[in] _function  the function, asked for each bound.
     */
    template<typename Function>
    piecewise_linear_distribution(
        std::size_t _count,
        RealType    _least,
        RealType    _most,
        Function    _function
    )
        : base_type(param_type(_count, _least, _most, _function))
    {}

    /**
     * @brief Makes a distribution of parameters taken from one.
     *
     * @param[in] _parameters  them.
     */
    explicit
    piecewise_linear_distribution(
        const param_type& _parameters
    )
        : base_type(_parameters)
    {}

    /**
     * @brief Gets the bounds.
     *
     * @return them, one more than there are intervals.
     */
    RE_STD_NODISCARD
    vector<result_type>
    intervals() const
    {
        return this->m_parameters.intervals();
    }

    /**
     * @brief Gets the densities.
     *
     * @return one a bound; the area under the lines between them is 1.
     */
    RE_STD_NODISCARD
    vector<result_type>
    densities() const
    {
        return this->m_parameters.densities();
    }

    /**
     * @brief Finds the least number a draw gives.
     *
     * @return the first bound.
     */
    RE_STD_NODISCARD
    result_type
    (min)() const
    {
        return this->m_parameters.least();
    }

    /**
     * @brief Finds the bound no draw reaches.
     *
     * @return the last bound.
     */
    RE_STD_NODISCARD
    result_type
    (max)() const
    {
        return this->m_parameters.most();
    }

    /**
     * @brief Draws a number with other parameters.
     *
     * @param[in,out] _generator   the generator.
     * @param[in]     _parameters  the parameters.
     * @return the number.
     */
    template<typename Generator>
    result_type
    operator()(
        Generator&        _generator,
        const param_type& _parameters
    )
    {
        for (;;)
        {
            const result_type which =
                internal::random_unit<result_type>(_generator);
            const result_type value = _parameters.place(
                which, internal::random_unit<result_type>(_generator));

            // one rounded up to the interval's end is drawn again
            if (!_parameters.reaches(which, value))
            {
                return value;
            }
        }
    }
};

}  // re_std


#endif  // RE_STD_RANDOM_PIECEWISE_LINEAR_DISTRIBUTION_HPP
