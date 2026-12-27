/*******************************************************************************
* djinterp [chart]                                               chart_frame.hpp
*
* The data of a chart, of vectors, of arrays and of members of a program's own
* structs: c/chart_frame.h's.
*   Each call gives the table back, for the next to follow it. What can not be
* done is said in it, and said again by a chart that is drawn of it.
*
* HOW TO USE
* ----------
*     struct sale { std::string region; int year; double units; };
*
*     chart::DChartFrame sales;
*
*     sales.add("region", rows, &sale::region)
*          .add("year", rows, &sale::year)
*          .add("units", rows, &sale::units)
*          .labelled("units", "Units, thousands");
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/chart/cpp/chart_frame.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  A FRAME
    -------
    1.  What a column is from
         1.  chart_from
    2.  The type
         1.  DChartFrame
*/

#ifndef DJINTERP_CHART_FRAME_HPP
#define DJINTERP_CHART_FRAME_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/chart_frame.h"         // dj_chart_frame
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t
// std
#include <chrono>            // std::chrono::system_clock
#include <cstddef>           // std::size_t
#include <initializer_list>  // std::initializer_list
#include <memory>            // std::unique_ptr
#include <string>            // std::string
#include <type_traits>       // std::is_same, std::is_signed
#include <utility>           // std::swap
#include <vector>            // std::vector


NS_DJINTERP
namespace chart
{


//==============================================================================
// 1.  A FRAME
//==============================================================================

// 1.1    What a column is from
//------------------------------------------------------------------------------
// 1.1.1
// chart_from
//   trait: which of dj_chart_from a type is: a number of C's, a truth or a
// text.
template<typename _Type>
struct chart_from
{
    static constexpr bool text  = std::is_same<_Type, const char*>::value;
    static constexpr bool parts = ( (std::is_same<_Type, float>::value) ||
                                    (std::is_same<_Type, double>::value) );
    static constexpr bool known = ( (text)   ||
                                    (parts)  ||
                                    (std::is_integral<_Type>::value) );
    static constexpr bool fits  = (sizeof(_Type) <= 8u);

    static_assert(known, "a column is from a number, a truth or a text");
    static_assert(fits, "a column is from numbers of eight bytes at the most");

    // the first of the whole numbers that has its sign, and how many on it is
    static constexpr ::dj_chart_from first =
        std::is_signed<_Type>::value ? D_CHART_FROM_INT8 : D_CHART_FROM_UINT8;
    static constexpr int             size  =
        (sizeof(_Type) == 1u)
        ? 0
        : (sizeof(_Type) == 2u)
        ? 1
        : (sizeof(_Type) == 4u)
        ? 2
        : 3;

    static constexpr ::dj_chart_from value =
        (text)
        ? D_CHART_FROM_TEXT
        : std::is_same<_Type, bool>::value
        ? D_CHART_FROM_BOOL
        : std::is_same<_Type, double>::value
        ? D_CHART_FROM_DOUBLE
        : std::is_same<_Type, float>::value
        ? D_CHART_FROM_FLOAT
        : static_cast< ::dj_chart_from>(static_cast<int>(first) + size);
};

// 1.2    The type
//------------------------------------------------------------------------------
// 1.2.1
// DChartFrame
//   class: a table: the C one, which frees itself, and is made of what C++ has.
class DChartFrame : public ::dj_chart_frame
{
public:
    /**
     * @brief Begins with no columns.
     */
    DChartFrame() D_NOEXCEPT
    {
        ::d_chart_frame_init(this);
    }

    /**
     * @brief Copies another table, and what was wrong with it.
     *
     * @param[in] _other  the other.
     */
    DChartFrame(
        const DChartFrame& _other
    )
    {
        ::d_chart_frame_init(this);

        if (_other.count > 0u)
        {
            (void)::d_chart_frame_take(this,
                                       &_other,
                                       NULL,
                                       _other.rows);
        }

        if (_other.fault.code != D_CHART_FAULT_NONE)
        {
            fault = _other.fault;
        }
    }

    /**
     * @brief Takes what another table has, leaving it none.
     *
     * @param[in,out] _other  the other.
     */
    DChartFrame(
        DChartFrame&& _other
    ) D_NOEXCEPT
        : ::dj_chart_frame(static_cast<const ::dj_chart_frame&>(_other))
    {
        ::d_chart_frame_init(&_other);
    }

    /**
     * @brief Frees the table.
     */
    ~DChartFrame()
    {
        ::d_chart_frame_release(this);
    }

    /**
     * @brief Takes what another table has, giving it this one's.
     *
     * @param[in] _other  the other, or a copy of it.
     * @return this table.
     */
    DChartFrame& operator=(
        DChartFrame _other
    ) D_NOEXCEPT
    {
        swap(_other);

        return *this;
    }

    /**
     * @brief Exchanges two tables.
     *
     * @param[in,out] _other  the other.
     */
    void swap(
        DChartFrame& _other
    ) D_NOEXCEPT
    {
        std::swap(static_cast< ::dj_chart_frame&>(*this),
                  static_cast< ::dj_chart_frame&>(_other));

        return;
    }

    /**
     * @brief Whether everything that was said of it could be done.
     *
     * @return false where fault says what could not.
     */
    D_NODISCARD
    bool whole() const D_NOEXCEPT
    {
        return (fault.code == D_CHART_FAULT_NONE);
    }

    /**
     * @brief Adds a column, copied from numbers, truths or texts that are so
     *        many bytes apart.
     *
     * @param[in] _name    what it is called; another than any there is.
     * @param[in] _first   the first of them; may be NULL only for none.
     * @param[in] _count   how many: as many as the other columns have.
     * @param[in] _stride  how many bytes on the next one is.
     * @return this table.
     */
    template<typename _Type>
    DChartFrame& add(
        const char*  _name,
        const _Type* _first,
        std::size_t  _count,
        std::size_t  _stride = sizeof(_Type)
    )
    {
        (void)::d_chart_frame_add(this,
                                  _name,
                                  chart_from<_Type>::value,
                                  _first,
                                  _stride,
                                  _count);

        return *this;
    }

    /**
     * @brief Adds a column of the numbers or the texts in a vector.
     *
     * @param[in] _name    what it is called.
     * @param[in] _values  them.
     * @return this table.
     */
    template<typename _Type>
    DChartFrame& add(
        const char*               _name,
        const std::vector<_Type>& _values
    )
    {
        return add(_name,
                   _values.data(),
                   _values.size());
    }

    /**
     * @brief Adds a column of the truths in a vector: "no" and "yes".
     *
     * @param[in] _name    what it is called.
     * @param[in] _values  them.
     * @return this table.
     */
    DChartFrame& add(
        const char*              _name,
        const std::vector<bool>& _values
    )
    {
        const std::unique_ptr<bool[]> truths(new bool[_values.size() + 1u]);

        for (std::size_t at = 0u; at < _values.size(); ++at)
        {
            truths[at] = _values[at];
        }

        return add(_name,
                   truths.get(),
                   _values.size());
    }

    /**
     * @brief Adds a column of the strings in a vector.
     *
     * @param[in] _name    what it is called.
     * @param[in] _values  them.
     * @return this table.
     */
    DChartFrame& add(
        const char*                     _name,
        const std::vector<std::string>& _values
    )
    {
        std::vector<const char*> texts;

        texts.reserve(_values.size());

        for (const std::string& value : _values)
        {
            texts.push_back(value.c_str());
        }

        return add(_name,
                   texts);
    }

    /**
     * @brief Adds a column of what a member is in each struct of a vector.
     *
     * @param[in] _name    what it is called.
     * @param[in] _rows    the structs, one a row.
     * @param[in] _member  the member: a number, a truth, a text or a string.
     * @return this table.
     */
    template<typename _Row,
             typename _Type>
    DChartFrame& add(
        const char*              _name,
        const std::vector<_Row>& _rows,
        _Type _Row::*            _member
    )
    {
        return add(_name,
                   _rows.empty() ? NULL : &(_rows.data()->*_member),
                   _rows.size(),
                   sizeof(_Row));
    }

    /**
     * @brief Adds a column of what a string is in each struct of a vector.
     *
     * @param[in] _name    what it is called.
     * @param[in] _rows    the structs, one a row.
     * @param[in] _member  the string.
     * @return this table.
     */
    template<typename _Row>
    DChartFrame& add(
        const char*              _name,
        const std::vector<_Row>& _rows,
        std::string _Row::*      _member
    )
    {
        std::vector<const char*> texts;

        texts.reserve(_rows.size());

        for (const _Row& row : _rows)
        {
            texts.push_back((row.*_member).c_str());
        }

        return add(_name,
                   texts);
    }

    /**
     * @brief Adds a column of times: seconds since 1970 began, by UTC.
     *
     * @param[in] _name     what it is called.
     * @param[in] _seconds  them.
     * @return this table.
     */
    DChartFrame& times(
        const char*                _name,
        const std::vector<double>& _seconds
    )
    {
        add(_name,
            _seconds);
        (void)::d_chart_frame_is_time(this,
                                      _name);

        return *this;
    }

    /**
     * @brief Adds a column of the times of a clock.
     *
     * @param[in] _name   what it is called.
     * @param[in] _times  them.
     * @return this table.
     */
    DChartFrame& times(
        const char*                                               _name,
        const std::vector<std::chrono::system_clock::time_point>& _times
    )
    {
        std::vector<double> seconds;

        seconds.reserve(_times.size());

        for (const std::chrono::system_clock::time_point& at : _times)
        {
            const std::chrono::duration<double> since = at.time_since_epoch();

            seconds.push_back(since.count());
        }

        return times(_name,
                     seconds);
    }

    /**
     * @brief Says what a column is called by a person.
     *
     * @param[in] _name   which.
     * @param[in] _label  what, with its unit; "" for nothing.
     * @return this table.
     */
    DChartFrame& labelled(
        const char* _name,
        const char* _label
    )
    {
        (void)::d_chart_frame_label(this,
                                    _name,
                                    _label);

        return *this;
    }

    /**
     * @brief Puts the names of a column in an order, and any that are not given
     *        after them.
     *
     * @param[in] _name   which column.
     * @param[in] _names  its names.
     * @return this table.
     */
    DChartFrame& ordered(
        const char*                        _name,
        std::initializer_list<const char*> _names
    )
    {
        (void)::d_chart_frame_order(
                    this,
                    _name,
                    _names.begin(),
                    static_cast<re_std::uint32_t>(_names.size()));

        return *this;
    }

    /**
     * @brief Finds a column.
     *
     * @param[in] _name  what it is called.
     * @return it, until the table has another; NULL for none.
     */
    D_NODISCARD
    const ::dj_chart_column* column(
        const char* _name
    ) const D_NOEXCEPT
    {
        return ::d_chart_frame_find(this,
                                    _name);
    }
};

static_assert(sizeof(DChartFrame) == sizeof( ::dj_chart_frame),
              "a DChartFrame is the C struct and adds nothing to it");

}  // namespace chart
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_CHART_FRAME_HPP
