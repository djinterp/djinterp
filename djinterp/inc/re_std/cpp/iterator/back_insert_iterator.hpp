/*******************************************************************************
* djinterp [re_std]                                     back_insert_iterator.hpp
*
* output-iterator adaptor that turns assignment-through-dereference
* into push_back on a container:
*
*     auto it = re_std::back_inserter(my_vector);
*     *it = 42;     // calls my_vector.push_back(42)
*     ++it;         // no-op
*
* the canonical use is plumbing into algorithms that write results:
*
*     re_std::copy(src.begin(), src.end(), re_std::back_inserter(dst));
*
* surface:
*   - operator*  -> *this    (the assignment-target hack)
*   - operator=(const T&)    -> container.push_back(value)
*   - operator=(T&&)         -> container.push_back(move(value)), from C++11
*   - operator++(), operator++(int)  -> *this  (no-op)
*
* The five member typedefs are all `void` except iterator_category =
* output_iterator_tag, per the standard, and from C++20 difference_type,
* which the algorithms of ranges ask of every iterator. That makes
* back_insert_iterator an OUTPUT iterator only: algorithms that read the
* dereferenced value won't compile against it (they shouldn't: there's
* nothing to read).
*
* HOW TO USE
* ----------
*   Include this header for re_std::back_insert_iterator and
* re_std::back_inserter, part of re_std's <iterator>.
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
* path:      /inc/re_std/cpp/iterator/back_insert_iterator.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.05.08
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_BACK_INSERT_ITERATOR_HPP
#define RE_STD_ITERATOR_BACK_INSERT_ITERATOR_HPP 1

// std
#include <cstddef>  // ptrdiff_t
// re_std
#include "../../config.hpp"         // RE_STD_* configuration
#include "../memory/addressof.hpp"  // addressof
#include "./std_iterator_tags.hpp"  // std_output_tag

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    #include "../utility/move.hpp"  // move
#endif


namespace re_std
{

// back_insert_iterator
//   class: output iterator whose assignment calls the container's push_back.
template<typename Container>
class back_insert_iterator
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

public:
    /**
     * @brief Makes an iterator that appends to _c with push_back.
     *
     * @param[in,out] _c  the container.
     */
    explicit RE_STD_CONSTEXPR_CPP20
    back_insert_iterator(
        Container& _c
    )
        : container(re_std::addressof(_c))
    {}

    /**
     * @brief Appends a copy of _value: container->push_back(_value).
     *
     * @param[in] _value  the value.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    back_insert_iterator& operator=(
        const typename Container::value_type& _value
    )
    {
        container->push_back(_value);

        return *this;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Appends _value, moved.
     *
     * @param[in] _value  the value.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    back_insert_iterator& operator=(
        typename Container::value_type&& _value
    )
    {
        container->push_back(re_std::move(_value));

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
    back_insert_iterator& operator*()
    {
        return *this;
    }

    /**
     * @brief Does nothing: every assignment appends.
     *
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP20
    back_insert_iterator& operator++()
    {
        return *this;
    }

    /**
     * @brief Does nothing (postfix).
     *
     * @return a copy of *this.
     */
    RE_STD_CONSTEXPR_CPP20
    back_insert_iterator operator++(
        int
    )
    {
        return *this;
    }
};

// ---- back_inserter factory ----

/**
 * @brief Makes a back_insert_iterator for _c.
 *
 * @param[in,out] _c  the container.
 * @return back_insert_iterator<Container>(_c).
 */
template<typename Container>
RE_STD_CONSTEXPR_CPP20
back_insert_iterator<Container>
back_inserter(
    Container& _c
)
{
    return back_insert_iterator<Container>(_c);
}

}  // re_std


#endif  // RE_STD_ITERATOR_BACK_INSERT_ITERATOR_HPP
