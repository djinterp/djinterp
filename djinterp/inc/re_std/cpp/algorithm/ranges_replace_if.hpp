/*******************************************************************************
* djinterp [re_std]                                        ranges_replace_if.hpp
*
* ranges::replace_if:
*   Puts a new value in the place of each element for which a predicate is
* true.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::replace_if, part of re_std's
* <algorithm>; it needs C++11 or later.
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
* requires:  C++11 <--> C++26
* path:      /inc/re_std/cpp/algorithm/ranges_replace_if.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ALGORITHM_RANGES_REPLACE_IF_HPP
#define RE_STD_ALGORITHM_RANGES_REPLACE_IF_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/identity.hpp"      // identity
#include "../functional/invoke.hpp"        // invoke
#include "../iterator/algorithm_requirements.hpp"  // is_permutable and its kin
#include "../iterator/projected.hpp"       // projected_value_t
#include "../ranges/borrowed_iterator_t.hpp"  // borrowed_iterator_t
#include "../ranges/iterator_t.hpp"        // iterator_t
#include "../ranges/range_checks.hpp"      // is_input_range and its kin
#include "../ranges/ranges_access.hpp"     // ranges::begin, end, size
#include "../type_traits/type_traits.hpp"  // enable_if, invoke_result, is_...
#include "../utility/move.hpp"             // move
#include "./ranges_asking.hpp"             // holds, relates
#include "./ranges_requirements.hpp"       // is_input_run and its kin


namespace re_std
{

namespace internal
{

    // ranges_replace_if_fn
    //   struct: ranges::replace_if.
    struct ranges_replace_if_fn
    {
        /**
         * @brief Puts a new value in the place of each element for which a
         *        predicate is true.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _pred   the predicate, called by invoke.
         * @param[in] _new    the value in its place.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end.
         */
        template<typename Iter,
                 typename Sent,
                 typename Pred,
                 typename Proj = identity,
                 typename New = projected_value_t<Iter, Proj>,
                 typename enable_if<
                     conjunction<
                         is_input_run<Iter, Sent>,
                         is_indirectly_writable<Iter, const New&>,
                         is_tested_by<Pred, Iter, Proj>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        Iter
        operator()(
            Iter       _first,
            Sent       _last,
            Pred       _pred,
            const New& _new,
            Proj       _proj = Proj()
        ) const
        {
            return run(
                re_std::move(_first),
                re_std::move(_last),
                _pred,
                _new,
                _proj);
        }

        /**
         * @brief The same of a range.
         *
         * @param[in] _range  the range.
         * @param[in] _pred   the predicate, called by invoke.
         * @param[in] _new    the value in its place.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end.
         */
        template<typename Range,
                 typename Pred,
                 typename Proj = identity,
                 typename New = projected_value_t<
                     ranges::iterator_t<Range>,
                     Proj>,
                 typename enable_if<
                     conjunction<
                         is_input_range<Range>,
                         is_indirectly_writable<ranges::iterator_t<Range>,
                                                const New&>,
                         is_tested_by<Pred,
                                      ranges::iterator_t<Range>,
                                      Proj>>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR_CPP14
        ranges::borrowed_iterator_t<Range>
        operator()(
            Range&&    _range,
            Pred       _pred,
            const New& _new,
            Proj       _proj = Proj()
        ) const
        {
            return run(
                ranges::begin(_range),
                ranges::end(_range),
                _pred,
                _new,
                _proj);
        }

    private:
        /**
         * @brief Does it.
         *
         * @param[in] _first  the first element.
         * @param[in] _last   the end.
         * @param[in] _pred   the predicate, called by invoke.
         * @param[in] _new    the value in its place.
         * @param[in] _proj   what is asked of each element, or given of it, by
         *                    invoke.
         * @return the end.
         */
        template<typename Iter,
                 typename Sent,
                 typename Pred,
                 typename Proj,
                 typename New>
        static RE_STD_CONSTEXPR_CPP14
        Iter
        run(
            Iter       _first,
            Sent       _last,
            Pred&      _pred,
            const New& _new,
            Proj&      _proj
        )
        {
            for (; _first != _last; ++_first)
            {
                if (holds(_pred, _proj, _first))
                {
                    *_first = _new;
                }
            }

            return _first;
        }
    };

}  // internal

namespace ranges
{

// replace_if
//   object: puts a new value in the place of each element for which a predicate
// is true.
#if RE_STD_LANG_HAS_INLINE_VARIABLES
    inline
#endif
RE_STD_CONSTEXPR re_std::internal::ranges_replace_if_fn replace_if{};

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ALGORITHM_RANGES_REPLACE_IF_HPP
