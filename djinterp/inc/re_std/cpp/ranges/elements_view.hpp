/*******************************************************************************
* djinterp [re_std]                                            elements_view.hpp
*
* elements_view view header:
*   elements_view<V, N> - projects each tuple-like element onto its N'th
* member.  keys_view and values_view are the N=0 and N=1 spellings.
*
*   WHY IT IS NOT JUST transform_view WITH A LAMBDA.
*   `r | transform([](auto& p){ return get<0>(p); })` returns by VALUE, which
* copies every key and makes the result read-only.  elements_view yields a
* REFERENCE into the underlying element, so `for (auto& k : keys(m)) k = ...`
* modifies the map's elements in place and no copy is made.  Preserving the
* reference is the entire reason this adaptor exists as its own type rather
* than as a convenience alias over transform.
*
*   THE REFERENCE TYPE IS COMPUTED, NOT ASSUMED.  It is whatever
* `get<N>(*base_iterator)` yields - which for a pair<const K, V>& is
* `const K&` for N=0 and `V&` for N=1, asymmetrically.  Hard-coding either
* would break the other, so the iterator derives it with decltype rather than
* naming a type.
*
*   STD IS C++20 (keys/values C++20, elements C++20); re_std IS C++11.
*
*   INTERFACE ASSUMPTIONS: see ADAPTOR_ASSUMPTIONS.txt in this directory.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::elements_view,
* re_std::ranges::keys_view_of and re_std::ranges::values_view_of, part of
* re_std's <ranges>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/ranges/elements_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_RANGES_ELEMENTS_VIEW_HPP
#define RE_STD_RANGES_ELEMENTS_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/type_traits.hpp"      // remove_cv, remove_reference
#include "../tuple/tuple.hpp"                  // tuple
#include "../tuple/tuple_get.hpp"              // get
#include "../utility/utility.hpp"              // operator
#include "./view_interface.hpp"                // view_interface
#include "../iterator/input_iterator_tag.hpp"  // input_iterator_tag
#include "./ranges_access.hpp"                 // begin, end
#include "./iterator_t.hpp"                    // iterator_t
#include "./sentinel_t.hpp"                    // sentinel_t


namespace re_std
{
namespace ranges
{

// elements_view
//   class: projects each element onto its N'th tuple member.
template<typename View,
         size_t Index>
class elements_view : public view_interface<elements_view<View, Index> >
{
private:
    // base_iterator
    //   type: the underlying view's iterator type.
    typedef iterator_t<View> base_iterator;

    // base_sentinel
    //   type: the underlying view's sentinel type.
    typedef sentinel_t<View> base_sentinel;

public:
    // sentinel
    //   class: the elements_view's sentinel, which the iterator meets at the
    // end.
    class sentinel
    {
    public:
        /**
         * @brief Constructs a sentinel over a value-initialized end.
         */
        sentinel()
            : m_end()
        {}

        /**
         * @brief Constructs a sentinel at the underlying range's end.
         *
         * @param[in] _e  the underlying view's sentinel.
         */
        explicit
        sentinel(
            const base_sentinel& _e
        )
            : m_end(_e)
        {}

        /**
         * @brief Returns the underlying sentinel.
         *
         * @return a copy of the underlying sentinel.
         */
        const base_sentinel& base() const
        {
            return m_end;
        }

    private:
        base_sentinel m_end;
    };

    // iterator
    //   class: the elements_view's iterator.
    class iterator
    {
    public:
        // reference
        //   type: re_std::get<Index> of the underlying reference, worked out,
        // not named: of a pair<const K, V>&, the first member is const K& and
        // the second V&.
        typedef decltype(re_std::get<Index>(*declval<base_iterator&>()))
            reference;

        // value_type
        //   type: the type of an element.
        typedef typename remove_cv<
            typename remove_reference<reference>::type>::type value_type;

        // difference_type
        //   type: the signed distance between two iterators.
        typedef ptrdiff_t difference_type;

        // pointer
        //   type: void: the iterator has no operator->.
        typedef void pointer;

        // iterator_category
        //   type: the iterator's category tag.
        typedef input_iterator_tag iterator_category;

        /**
         * @brief Constructs an iterator that refers to no element.
         */
        iterator()
            : m_it()
        {}

        /**
         * @brief Constructs an iterator at _it in the underlying view.
         *
         * @param[in] _it  the position in the underlying view.
         */
        explicit
        iterator(
            const base_iterator& _it
        )
            : m_it(_it)
        {}

        /**
         * @brief Returns the underlying iterator.
         *
         * @return a copy of the underlying iterator.
         */
        const base_iterator& base() const
        {
            return m_it;
        }

        /**
         * @brief Returns the Index-th member of the tuple-like element the
         *        iterator refers to.
         *
         * @return re_std::get<Index> of the current element.
         */
        reference operator*() const
        {
            return re_std::get<Index>(*m_it);
        }

        /**
         * @brief Advances the iterator to the next element.
         *
         * @return *this.
         */
        iterator& operator++()
        {
            ++m_it;

            return *this;
        }

        /**
         * @brief Advances the iterator to the next element.
         *
         * @return the iterator as it was before the increment.
         */
        iterator operator++(
            int
        )
        {
            iterator t = *this;
            ++(*this);

            return t;
        }

        /**
         * @brief Compares two iterators for equality.
         *
         * @param[in] _a  the iterator on the left.
         * @param[in] _b  the iterator on the right.
         * @return true when both refer to the same position.
         */
        friend
        bool operator==(
            const iterator& _a,
            const iterator& _b
        )
        {
            return _a.m_it == _b.m_it;
        }

        /**
         * @brief Compares two iterators for inequality.
         *
         * @param[in] _a  the iterator on the left.
         * @param[in] _b  the iterator on the right.
         * @return true when they refer to different positions.
         */
        friend
        bool operator!=(
            const iterator& _a,
            const iterator& _b
        )
        {
            return !(_a.m_it == _b.m_it);
        }

        /**
         * @brief Tests whether the iterator has reached the sentinel.
         *
         * @param[in] _a  the iterator.
         * @param[in] _s  the sentinel.
         * @return true when the iterator is at the end.
         */
        friend
        bool operator==(
            const iterator& _a,
            const sentinel& _s
        )
        {
            return _a.m_it == _s.base();
        }

        /**
         * @brief Tests whether the iterator has reached the sentinel.
         *
         * @param[in] _s  the sentinel.
         * @param[in] _a  the iterator.
         * @return true when the iterator is at the end.
         */
        friend
        bool operator==(
            const sentinel& _s,
            const iterator& _a
        )
        {
            return _a.m_it == _s.base();
        }

        /**
         * @brief Tests whether the iterator has not reached the sentinel.
         *
         * @param[in] _a  the iterator.
         * @param[in] _s  the sentinel.
         * @return true when the iterator is short of the end.
         */
        friend
        bool operator!=(
            const iterator& _a,
            const sentinel& _s
        )
        {
            return !(_a.m_it == _s.base());
        }

        /**
         * @brief Tests whether the iterator has not reached the sentinel.
         *
         * @param[in] _s  the sentinel.
         * @param[in] _a  the iterator.
         * @return true when the iterator is short of the end.
         */
        friend
        bool operator!=(
            const sentinel& _s,
            const iterator& _a
        )
        {
            return !(_a.m_it == _s.base());
        }

    private:
        base_iterator m_it;
    };

    /**
     * @brief Constructs the view over a value-initialized base.
     */
    elements_view()
        : m_base()
    {}

    /**
     * @brief Constructs the view of the Index-th members of _base's tuple-like
     *        elements.
     *
     * @param[in] _base  the view of tuple-like elements.
     */
    explicit
    elements_view(
        View _base
    )
        : m_base(static_cast<View&&>(_base))
    {}

    /**
     * @brief Returns an iterator to the view's first element.
     *
     * @return an iterator to the first element's member.
     */
    iterator begin()
    {
        return iterator(ranges::begin(m_base));
    }

    /**
     * @brief Returns a sentinel at the underlying view's end.
     *
     * @return the underlying end, wrapped.
     */
    sentinel end()
    {
        return sentinel(ranges::end(m_base));
    }

private:
    View m_base;
};

// keys_view_of
//   struct: the elements_view of the first members: what views::keys gives.
// Like values_view_of, a spelling of elements_view, not a type of its own.
template<typename View>
struct keys_view_of
{
    // type
    //   type: elements_view<View, 0>, the view of the first members.
    typedef elements_view<View, 0> type;
};

// values_view_of
//   struct: the elements_view of the second members: what views::values gives.
template<typename View>
struct values_view_of
{
    // type
    //   type: elements_view<View, 1>, the view of the second members.
    typedef elements_view<View, 1> type;
};

}  // ranges
}

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_ELEMENTS_VIEW_HPP
