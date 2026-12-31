/*******************************************************************************
* re_std [iterator]                                          insert_iterator.hpp
*
* output-iterator adaptor that inserts at a tracked position via
* container.insert(iter, value). Unlike back/front_inserter, this
* preserves the source ORDER of elements when a range is inserted:
*
*     // dst = { 10, 20, 30 }, with hint = dst.begin() + 1 (between 10 and 20)
*     copy(src.begin(), src.end(), inserter(dst, dst.begin() + 1));
*     // After copying { 1, 2, 3 }: dst = { 10, 1, 2, 3, 20, 30 }
*
* the trick is that container.insert(it, value) returns an iterator
* to the newly-inserted element. We advance our internal iterator to
* the position AFTER it, so the next insert lands one further along —
* which keeps the source order intact.
*
* this is the only one of the three insert iterator adaptors whose
* internal state is non-trivial.
*
* HOW TO USE
* ----------
*   Include this header for re_std::insert_iterator and re_std::container_type,
* part of re_std's <iterator>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/iterator/insert_iterator.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.08
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_ITERATOR_INSERT_ITERATOR_HPP
#define RE_STD_ITERATOR_INSERT_ITERATOR_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // std
    #include <cstddef>  // size_t

    #include "./output_iterator_tag.hpp"  // output_iterator_tag
    #include "../utility/move.hpp"        // move


namespace re_std
{

// insert_iterator
//   class: output iterator whose assignment calls the container's insert.
template<typename Container>
class insert_iterator
{
public:
    // iterator_category
    //   type: output_iterator_tag.
    typedef output_iterator_tag iterator_category;

    // value_type
    //   type: void: an output iterator has no value type.
    typedef void value_type;

    // difference_type
    //   type: void: an output iterator has no difference type before C++20.
    typedef void difference_type;

    // pointer
    //   type: void: an output iterator has no pointer type.
    typedef void pointer;

    // reference
    //   type: void: an output iterator has no reference type.
    typedef void reference;

    // container_type
    //   type: Container, the container written to.
    typedef Container container_type;

protected:
    Container*                   container;
    typename Container::iterator iter;

public:
    /**
     * @brief Makes an iterator that inserts into _c before _i, and then after
     *        what it inserted.
     *
     * @param[in,out] _c  the container.
     * @param[in]     _i  where the first insertion goes.
     */
    insert_iterator(
        Container&                   _c,
        typename Container::iterator _i
    )
        : container(&_c),
          iter(_i)
    {}

    /**
     * @brief Inserts a copy of _value at the position, then steps past it, as
     *        std says.
     *
     * @param[in] _value  the value.
     * @return *this.
     */
    insert_iterator& operator=(
        const typename Container::value_type& _value
    )
    {
        // the standard says: iter = container->insert(iter, value);
        // followed by ++iter. The simpler form is to assign to
        // post-increment of insert's return.
        iter = container->insert(iter,
                                 _value);
        ++iter;

        return *this;
    }

    /**
     * @brief Inserts _value, moved, at the position, then steps past it.
     *
     * @param[in] _value  the value.
     * @return *this.
     */
    insert_iterator& operator=(
        typename Container::value_type&& _value
    )
    {
        iter = container->insert(iter,
                                 re_std::move(_value));
        ++iter;

        return *this;
    }

    /**
     * @brief Returns the iterator itself, so *it = v assigns through operator=.
     *
     * @return *this.
     */
    insert_iterator& operator*()
    {
        return *this;
    }

    /**
     * @brief Does nothing: operator= moves the position.
     *
     * @return *this.
     */
    insert_iterator& operator++()
    {
        return *this;
    }

    /**
     * @brief Does nothing (postfix).
     *
     * @return *this.
     */
    insert_iterator& operator++(
        int
    )
    {
        return *this;
    }
};

// ---- inserter factory ----

/**
 * @brief Makes an insert_iterator for _c at _i.
 *
 * @param[in,out] _c  the container.
 * @param[in]     _i  where the first insertion goes.
 * @return insert_iterator<Container>(_c, _i).
 */
template<typename Container>
insert_iterator<Container>
inserter(
    Container&                   _c,
    typename Container::iterator _i
)
{
    return insert_iterator<Container>(_c,
                                      _i);
}

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_INSERT_ITERATOR_HPP
