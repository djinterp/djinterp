/*******************************************************************************
* djinterp [re_std]                                          insert_iterator.hpp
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
* the position AFTER it, so the next insert lands one further along,
* which keeps the source order intact.
*
* this is the only one of the three insert iterator adaptors whose
* internal state is non-trivial, and so ++ gives a reference to it, postfix
* too: a copy would go on inserting at a place that is no longer the right
* one.
*
* HOW TO USE
* ----------
*   Include this header for re_std::insert_iterator and re_std::inserter, part
* of re_std's <iterator>.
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
* path:      /inc/re_std/cpp/iterator/insert_iterator.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.05.08
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_INSERT_ITERATOR_HPP
#define RE_STD_ITERATOR_INSERT_ITERATOR_HPP 1

// std
#include <cstddef>  // ptrdiff_t
// re_std
#include "../../config.hpp"         // RE_STD_* configuration
#include "../memory/addressof.hpp"  // addressof
#include "./std_iterator_tags.hpp"  // std_output_tag

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    #include "../utility/move.hpp"  // move
#endif

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // re_std
    #include "../ranges/iterator_t.hpp"  // iterator_t
#endif


namespace re_std
{

namespace internal
{

    // insert_position
    //   trait: the type of a place in a container: from C++20 that of what
    // begin gives for it, and until then the iterator that it names.
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    template<typename Container>
    struct insert_position
    {
        // type
        //   type: iterator_t<Container>.
        typedef iterator_t<Container> type;
    };
#else
    template<typename Container>
    struct insert_position
    {
        // type
        //   type: Container::iterator.
        typedef typename Container::iterator type;
    };
#endif

}  // internal

// insert_iterator
//   class: output iterator whose assignment inserts at a place and steps past
// it.
template<typename Container>
class insert_iterator
{
public:
    // iterator_category
    //   type: std's output_iterator_tag, so that std's algorithms take the
    // adaptor; re_std's iterator_traits reads it as its own.
    typedef internal::std_output_tag iterator_category;

    // value_type
    //   type: void: an output iterator has no value type.
    typedef void value_type;

    // difference_type
    //   type: void: an output iterator has no difference type before C++20.
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    typedef std::ptrdiff_t difference_type;
#else
    typedef void difference_type;
#endif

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
    Container* container;
    typename internal::insert_position<Container>::type iter;

public:
    /**
     * @brief Makes an iterator that inserts into _c before _it.
     *
     * @param[in,out] _c  the container.
     * @param[in]     _it  the place.
     */
    RE_STD_CONSTEXPR_CPP20
    insert_iterator(
        Container&                                          _c,
        typename internal::insert_position<Container>::type _it
    )
        : container(re_std::addressof(_c)),
          iter(_it)
    {}

    /**
     * @brief Inserts a copy of _value at the place, and steps past it.
     *
     * @param[in] _value  the value.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    insert_iterator& operator=(
        const typename Container::value_type& _value
    )
    {
        iter = container->insert(iter,
                                 _value);
        ++iter;

        return *this;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Inserts _value, moved, and steps past it.
     *
     * @param[in] _value  the value.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    insert_iterator& operator=(
        typename Container::value_type&& _value
    )
    {
        iter = container->insert(iter,
                                 re_std::move(_value));
        ++iter;

        return *this;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Returns the iterator itself, so *it = v assigns through operator=:
     *        the output iterator's usual form.
     *
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    insert_iterator& operator*()
    {
        return *this;
    }

    /**
     * @brief Does nothing: every assignment steps by itself.
     *
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    insert_iterator& operator++()
    {
        return *this;
    }

    /**
     * @brief Does nothing (postfix).
     *
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    insert_iterator& operator++(
        int
    )
    {
        return *this;
    }
};

// ---- inserter factory ----

/**
 * @brief Makes an insert_iterator for _c.
 *
 * @param[in,out] _c  the container.
 * @param[in]     _it  the place.
 * @return insert_iterator<Container>(_c, _it).
 */
template<typename Container>
RE_STD_CONSTEXPR_CPP20
insert_iterator<Container>
inserter(
    Container&                                          _c,
    typename internal::insert_position<Container>::type _it
)
{
    return insert_iterator<Container>(_c, _it);
}

}  // re_std


#endif  // RE_STD_ITERATOR_INSERT_ITERATOR_HPP
