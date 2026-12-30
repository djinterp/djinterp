/*******************************************************************************
* djinterp [container]                                 sequence_parity_tests.cpp
*
*   C's sequences against C++'s: dj_vector, dj_array and their two of pointers
* against std::vector, and dj_circular_array against a std::deque of bounded
* length. A random script is run on each pair, and after every call its status
* and the elements are compared, in order.
*   The calls are given elements of the sequence itself now and then, which
* std::vector takes too, wherever its storage goes meanwhile. The elements are
* of one, four and twelve bytes.
*   In DTest's C face, built at C++11, C++17 and C++23.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/cpp/container/parity/sequence_parity_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <algorithm>  // std::reverse, std::rotate, std::sort, std::swap
#include <cstddef>    // std::size_t
#include <cstdio>     // std::printf
#include <cstdlib>    // std::free
#include <cstring>    // std::memcmp
#include <deque>      // std::deque
#include <random>     // std::mt19937
#include <vector>     // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/c/container/array/array.h"  // dj_array
#include "../../../../../inc/djinterp/c/container/array/circular_array.h"  // dj_circular_array
#include "../../../../../inc/djinterp/c/container/array/ptr_array.h"  // dj_ptr_array
#include "../../../../../inc/djinterp/c/container/buffer/buffer_common.h"  // d_buffer_common_*
#include "../../../../../inc/djinterp/c/container/vector/ptr_vector.h"  // dj_ptr_vector
#include "../../../../../inc/djinterp/c/container/vector/vector.h"  // dj_vector
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


NS_DJINTERP
NS_TESTING

namespace
{
    // OK, NO, RANGE, EMPTY, FULL
    //   constant: the statuses the calls end with.
    constexpr int OK    = D_CONTAINER_STATUS_OK;
    constexpr int NO    = D_CONTAINER_STATUS_NO;
    constexpr int RANGE = D_CONTAINER_STATUS_INDEX_RANGE;
    constexpr int EMPTY = D_CONTAINER_STATUS_EMPTY;
    constexpr int FULL  = D_CONTAINER_STATUS_FULL;

    // NOWHERE
    //   constant: the position of an index outside a sequence.
    constexpr std::size_t NOWHERE = static_cast<std::size_t>(-1);

    // DTriple
    //   struct: an element of twelve bytes.
    struct DTriple
    {
        int part[3];
    };

    // operator==
    //   function: whether all three parts are equal.
    bool
    operator==(
        const DTriple& _a,
        const DTriple& _b
    )
    {
        return ( (_a.part[0] == _b.part[0])  &&
                 (_a.part[1] == _b.part[1])  &&
                 (_a.part[2] == _b.part[2]) );
    }

    // operator<
    //   function: by the first part.
    bool
    operator<(
        const DTriple& _a,
        const DTriple& _b
    )
    {
        return (_a.part[0] < _b.part[0]);
    }

    // make
    //   function: the element that stands for a number.
    template<typename Type>
    Type
    make(
        unsigned _number
    )
    {
        return static_cast<Type>(_number);
    }

    // make<DTriple>
    //   function: a triple, its three parts told from the number.
    template<>
    DTriple
    make<DTriple>(
        unsigned _number
    )
    {
        const int     number = static_cast<int>(_number);
        const DTriple out    = { { number, number * 7, -number } };

        return out;
    }

    // order
    //   function: a comparator of C's.
    template<typename Type>
    int
    order(
        const void* _a,
        const void* _b
    )
    {
        const Type& a = *static_cast<const Type*>(_a);
        const Type& b = *static_cast<const Type*>(_b);

        return (b < a) - (a < b);
    }

    // DRandom
    //   struct: what the scripts draw their numbers from.
    struct DRandom
    {
        std::mt19937 source;

        // below
        //   method: a random number from 0 up to, not including, the count.
        std::size_t below(
            std::size_t _count
        )
        {
            return static_cast<std::size_t>(source() % _count);
        }

        // index
        //   an index into a sequence so long, now and then outside it
        dj_index index(
            std::size_t _size
        )
        {
            return static_cast<dj_index>(below((2u * _size) + 5u)) -
                   static_cast<dj_index>(_size) - 2;
        }

        // elements
        //   a few of them
        template<typename Type>
        std::vector<Type> elements(
            std::size_t _most
        )
        {
            std::vector<Type> out;

            for (std::size_t left = below(_most + 1u); left > 0u; --left)
            {
                out.push_back(make<Type>(static_cast<unsigned>(below(9u))));
            }

            return out;
        }
    };

    // place
    //   function: the position an index names: from the end where the index is
    // negative, the end itself among them, and NOWHERE outside.
    std::size_t
    place(
        dj_index    _index,
        std::size_t _size
    )
    {
        const dj_index at = (_index < 0)
                            ? (_index + static_cast<dj_index>(_size))
                            : _index;

        return ( (at < 0) ||
                 (at > static_cast<dj_index>(_size)) )
               ? NOWHERE
               : static_cast<std::size_t>(at);
    }

    // same_elements
    //   function: whether an array of C's holds what a sequence does.
    template<typename Type,
             typename Sequence>
    bool
    same_elements(
        const void*     _elements,
        std::size_t     _count,
        const Sequence& _expected
    )
    {
        const Type* const elements = static_cast<const Type*>(_elements);

        return ( (_count == _expected.size()) &&
                 ( (_count == 0u) ||
                   (std::equal(_expected.begin(),
                               _expected.end(),
                               elements)) ) );
    }

    // told
    //   function: whether a call ended as it should; where not, both are
    // printed.
    bool
    told(
        const char* _sequence,
        const char* _call,
        unsigned    _seed,
        unsigned    _step,
        int         _status,
        int         _expected,
        bool        _same
    )
    {
        if ( (_status == _expected) &&
             (_same) )
        {
            return true;
        }

        std::printf("  %s, seed %u, step %u: %s gave %d, not %d%s\n",
                    _sequence,
                    _seed,
                    _step,
                    _call,
                    _status,
                    _expected,
                    (_same) ? "" : ", and the elements differ");

        return false;
    }

    //==========================================================================
    // 1.  THE VECTOR
    //==========================================================================

    // vector_script
    //   function: one random script on a dj_vector and a std::vector; whether
    // they agreed throughout.
    template<typename Type>
    bool
    vector_script(
        unsigned _seed
    )
    {
        DRandom           random = { std::mt19937(_seed) };
        std::vector<Type> cpp;
        struct dj_vector* c      = D_NULLPTR;
        bool              ok     = true;

        if (d_container_code(d_vector_new(sizeof(Type),
                                          random.below(4u),
                                          &c)) != OK)
        {
            return false;
        }

        for (unsigned step = 0;
             ( (ok) &&
               (step < 200u) );
             ++step)
        {
            const std::vector<Type> some  = random.elements<Type>(4u);
            const Type              value =
                make<Type>(static_cast<unsigned>(random.below(9u)));
            const std::size_t       size  = cpp.size();
            const dj_index          from  = random.index(size);
            const dj_index          to    = random.index(size);
            const std::size_t       start = place(from,
                                                  size);
            const std::size_t       end   = place(to,
                                                  size);
            const bool              has   = ( (start != NOWHERE) &&
                                              (start < size) );
            const bool              both  = ( (has)             &&
                                              (end != NOWHERE)  &&
                                              (end < size) );
            const std::size_t       own   = random.below(size + 1u);
            const bool              given = ( (own < size) &&
                                              (random.below(3u) == 0u) );
            const char*             call  = "";
            int                     status   = OK;
            int                     expected = OK;

            // one of its own elements, or another
            const void* const source = (given)
                ? static_cast<const Type*>(c->elements) + own
                : &value;
            const Type        added  = (given) ? cpp[own] : value;

            // its own elements from one on, or others
            const void* const sources = (given)
                ? static_cast<const Type*>(c->elements) + own
                : some.data();
            const std::vector<Type> all = (given)
                ? std::vector<Type>(cpp.begin() +
                                        static_cast<std::ptrdiff_t>(own),
                                    cpp.end())
                : some;

            const auto at = [&cpp](std::size_t _place)
            {
                return cpp.begin() + static_cast<std::ptrdiff_t>(_place);
            };

            // it is kept short, for its own elements double it
            if (size > 60u)
            {
                call   = "clear";
                d_vector_clear(c);
                cpp.clear();
                ok = told("vector",
                          call,
                          _seed,
                          step,
                          OK,
                          OK,
                          same_elements<Type>(c->elements,
                                              c->count,
                                              cpp));
                continue;
            }

            switch (random.below(24u))
            {
                case 0: case 1:
                    call   = "push_back";
                    status = d_container_code(d_vector_push_back(c,
                                                                 source));
                    cpp.push_back(added);
                    break;
                case 2:
                    call   = "push_front";
                    status = d_container_code(d_vector_push_front(c,
                                                                  source));
                    cpp.insert(cpp.begin(),
                               added);
                    break;
                case 3:
                    call   = "append_element";
                    status = d_container_code(d_vector_append_element(c,
                                                                      source));
                    cpp.push_back(added);
                    break;
                case 4:
                    call   = "prepend_element";
                    status = d_container_code(d_vector_prepend_element(c,
                                                                       source));
                    cpp.insert(cpp.begin(),
                               added);
                    break;
                case 5: case 6:
                    call     = "insert_element";
                    status   =
                        d_container_code(d_vector_insert_element(c,
                                                                 from,
                                                                 source));
                    expected = (start == NOWHERE) ? RANGE : OK;

                    if (expected == OK)
                    {
                        cpp.insert(at(start),
                                   added);
                    }

                    break;
                case 7: case 8:
                    call     = "insert_elements";
                    status   =
                        d_container_code(d_vector_insert_elements(c,
                                                                  from,
                                                                  sources,
                                                                  all.size()));
                    expected = ( (start == NOWHERE) &&
                                 (!all.empty()) ) ? RANGE
                                                  : OK;

                    if ( (expected == OK) &&
                         (start != NOWHERE) )
                    {
                        cpp.insert(at(start),
                                   all.begin(),
                                   all.end());
                    }

                    break;
                case 9:
                    call   = "append_elements";
                    status =
                        d_container_code(d_vector_append_elements(c,
                                                                  sources,
                                                                  all.size()));
                    cpp.insert(cpp.end(),
                               all.begin(),
                               all.end());
                    break;
                case 10:
                    call   = "prepend_elements";
                    status =
                        d_container_code(d_vector_prepend_elements(c,
                                                                   sources,
                                                                   all.size()));
                    cpp.insert(cpp.begin(),
                               all.begin(),
                               all.end());
                    break;
                case 11:
                {
                    const std::vector<Type> whole = cpp;

                    call   = "append_vector, of itself";
                    status = d_container_code(d_vector_append_vector(c,
                                                                     c));
                    cpp.insert(cpp.end(),
                               whole.begin(),
                               whole.end());
                    break;
                }
                case 12:
                {
                    const std::vector<Type> whole = cpp;

                    call   = "prepend_vector, of itself";
                    status = d_container_code(d_vector_prepend_vector(c,
                                                                      c));
                    cpp.insert(cpp.begin(),
                               whole.begin(),
                               whole.end());
                    break;
                }
                case 13:
                {
                    const bool back = (random.below(2u) == 0u);
                    Type       out  = value;

                    call     = (back) ? "pop_back" : "pop_front";
                    status   =
                        (back) ? d_container_code(d_vector_pop_back(c,
                                                                    &out))
                               : d_container_code(d_vector_pop_front(c,
                                                                     &out));
                    expected = (cpp.empty()) ? EMPTY : OK;

                    if (!cpp.empty())
                    {
                        ok = (out == ((back) ? cpp.back() : cpp.front()));
                        cpp.erase((back) ? (cpp.end() - 1) : cpp.begin());
                    }

                    break;
                }
                case 14: case 15:
                    call     = "erase";
                    status   = d_container_code(d_vector_erase(c,
                                                               from));
                    expected = (has) ? OK : RANGE;

                    if (has)
                    {
                        cpp.erase(at(start));
                    }

                    break;
                case 16:
                    call     = "erase_through";
                    status   = d_container_code(d_vector_erase_through(c,
                                                                       from,
                                                                       to));
                    expected = ( (both) &&
                                 (start <= end) ) ? OK : RANGE;

                    if (expected == OK)
                    {
                        cpp.erase(at(start),
                                  at(end + 1u));
                    }

                    break;
                case 17:
                    call     = "set";
                    status   = d_container_code(d_vector_set(c,
                                                             from,
                                                             source));
                    expected = (has) ? OK : RANGE;

                    if (has)
                    {
                        cpp[start] = added;
                    }

                    break;
                case 18:
                    call     = "swap";
                    status   = d_container_code(d_vector_swap(c,
                                                              from,
                                                              to));
                    expected = (both) ? OK : RANGE;

                    if (both)
                    {
                        std::swap(cpp[start],
                                  cpp[end]);
                    }

                    break;
                case 19:
                {
                    const std::size_t wanted = random.below(size + 6u);

                    if (random.below(2u) == 0u)
                    {
                        call   = "resize";
                        status = d_container_code(d_vector_resize(c,
                                                                  wanted));
                        cpp.resize(wanted,
                                   make<Type>(0u));
                    }
                    else
                    {
                        call   = "resize_fill";
                        status = d_container_code(d_vector_resize_fill(c,
                                                                       wanted,
                                                                       source));
                        cpp.resize(wanted,
                                   added);
                    }

                    break;
                }
                case 20:
                    call   = "reverse";
                    status = d_container_code(d_vector_reverse(c));
                    std::reverse(cpp.begin(),
                                 cpp.end());
                    break;
                case 21:
                    call = "sort";
                    d_vector_sort(c,
                                  order<Type>);
                    std::sort(cpp.begin(),
                              cpp.end());
                    break;
                case 22:
                {
                    struct dj_vector* copy = D_NULLPTR;

                    call   = "new_copy";
                    status = d_container_code(d_vector_new_copy(c,
                                                                &copy));
                    d_vector_free(c);
                    c = copy;
                    break;
                }
                default:
                    call = "a change of its capacity";

                    switch (random.below(4u))
                    {
                        case 0:
                            status =
                                d_container_code(d_vector_reserve(c,
                                                                  size + 3u));
                            break;
                        case 1:
                            status =
                                d_container_code(d_vector_shrink_to_fit(c));
                            break;
                        case 2:
                            status = d_container_code(d_vector_maybe_shrink(c));
                            break;
                        default:
                            status = d_container_code(d_vector_grow(c));
                            break;
                    }
                    break;
            }

            ok = told("vector",
                      call,
                      _seed,
                      step,
                      status,
                      expected,
                      ( (ok) &&
                        (same_elements<Type>(c->elements,
                                             c->count,
                                             cpp)) ));

            // what it says of its elements
            void*       element = D_NULLPTR;
            std::size_t where   = 0;
            const auto  first   = std::find(cpp.begin(),
                                            cpp.end(),
                                            value);
            const auto  last    = std::find(cpp.rbegin(),
                                            cpp.rend(),
                                            value);
            const auto  now     = place(from,
                                        cpp.size());
            const bool  is      = ( (now != NOWHERE) &&
                                    (now < cpp.size()) );

            status = d_container_code(d_vector_at(c,
                                                  from,
                                                  &element));
            ok     = ( (ok)                             &&
                       (status == ((is) ? OK : RANGE))  &&
                       ( (!is) ||
                         (*static_cast<const Type*>(element) == cpp[now]) ) );

            status = d_container_code(d_vector_find(c,
                                                    &value,
                                                    order<Type>,
                                                    &where));
            ok     = ( (ok)                                          &&
                       (status == ((first == cpp.end()) ? NO : OK))  &&
                       ( (status != OK) ||
                         (where == static_cast<std::size_t>(
                                       first - cpp.begin())) ) );

            status = d_container_code(d_vector_find_last(c,
                                                         &value,
                                                         order<Type>,
                                                         &where));
            ok     = ( (ok)                                           &&
                       (status == ((last == cpp.rend()) ? NO : OK))   &&
                       ( (status != OK) ||
                         (where == static_cast<std::size_t>(
                                       (cpp.rend() - last) - 1)) )    &&
                       (d_vector_count_value(c,
                                             &value,
                                             order<Type>) ==
                        static_cast<std::size_t>(std::count(cpp.begin(),
                                                            cpp.end(),
                                                            value)))  &&
                       (d_container_code(d_vector_is_empty(
                           c)) == ((cpp.empty()) ? OK : NO))          &&
                       (d_vector_capacity(c) >= cpp.size()) );

            if (!ok)
            {
                std::printf("  vector, seed %u, step %u: what it says of its "
                            "elements, after %s\n",
                            _seed,
                            step,
                            call);
            }
        }

        d_vector_free(c);

        return ok;
    }

    //==========================================================================
    // 2.  THE VECTOR OF POINTERS
    //==========================================================================

    // ptr_vector_script
    //   function: one random script on a dj_ptr_vector and a std::vector of
    // pointers; whether they agreed throughout.
    bool
    ptr_vector_script(
        unsigned _seed
    )
    {
        static int VALUES[9] = { 0, 1, 2, 3, 4, 5, 6, 7, 8 };

        DRandom               random = { std::mt19937(_seed) };
        std::vector<void*>    cpp;
        struct dj_ptr_vector* c      = D_NULLPTR;
        bool                  ok     = true;

        if (d_container_code(d_ptr_vector_new(random.below(4u),
                                              &c)) != OK)
        {
            return false;
        }

        for (unsigned step = 0;
             ( (ok) &&
               (step < 200u) );
             ++step)
        {
            const std::size_t  size  = cpp.size();
            const dj_index     from  = random.index(size);
            const dj_index     to    = random.index(size);
            const std::size_t  start = place(from,
                                             size);
            const std::size_t  end   = place(to,
                                             size);
            const bool         has   = ( (start != NOWHERE) &&
                                         (start < size) );
            const bool         both  = ( (has)             &&
                                         (end != NOWHERE)  &&
                                         (end < size) );
            void* const        value = &VALUES[random.below(9u)];
            const std::size_t  own   = random.below(size + 1u);
            const bool         given = ( (own < size) &&
                                         (random.below(3u) == 0u) );
            std::vector<void*> all;
            const char*        call     = "";
            int                status   = OK;
            int                expected = OK;

            for (std::size_t i = random.below(5u); i > 0u; --i)
            {
                all.push_back(&VALUES[random.below(9u)]);
            }

            const std::vector<void*> others = all;

            // its own pointers from one on, or others
            if (given)
            {
                all.assign(cpp.begin() + static_cast<std::ptrdiff_t>(own),
                           cpp.end());
            }

            const void** const sources = const_cast<const void**>(
                (given) ? (c->elements + own) : others.data());

            const auto at = [&cpp](std::size_t _place)
            {
                return cpp.begin() + static_cast<std::ptrdiff_t>(_place);
            };

            if (size > 60u)
            {
                d_ptr_vector_clear(c);
                cpp.clear();
                continue;
            }

            switch (random.below(18u))
            {
                case 0: case 1:
                    call   = "push_back";
                    status = d_container_code(d_ptr_vector_push_back(c,
                                                                     value));
                    cpp.push_back(value);
                    break;
                case 2:
                    call   = "push_front";
                    status = d_container_code(d_ptr_vector_push_front(c,
                                                                      value));
                    cpp.insert(cpp.begin(),
                               value);
                    break;
                case 3:
                    call     = "insert";
                    status   = d_container_code(d_ptr_vector_insert(c,
                                                                    from,
                                                                    value));
                    expected = (start == NOWHERE) ? RANGE : OK;

                    if (expected == OK)
                    {
                        cpp.insert(at(start),
                                   value);
                    }

                    break;
                case 4: case 5:
                    call     = "insert_range";
                    status   =
                        d_container_code(d_ptr_vector_insert_range(c,
                                                                   from,
                                                                   sources,
                                                                   all.size()));
                    expected = ( (start == NOWHERE) &&
                                 (!all.empty()) ) ? RANGE
                                                  : OK;

                    if ( (expected == OK) &&
                         (start != NOWHERE) )
                    {
                        cpp.insert(at(start),
                                   all.begin(),
                                   all.end());
                    }

                    break;
                case 6:
                    call   = "append";
                    status = d_container_code(d_ptr_vector_append(c,
                                                                  sources,
                                                                  all.size()));
                    cpp.insert(cpp.end(),
                               all.begin(),
                               all.end());
                    break;
                case 7:
                    call   = "prepend";
                    status = d_container_code(d_ptr_vector_prepend(c,
                                                                   sources,
                                                                   all.size()));
                    cpp.insert(cpp.begin(),
                               all.begin(),
                               all.end());
                    break;
                case 8:
                {
                    const std::vector<void*> whole = cpp;
                    const bool               after = (random.below(2u) == 0u);

                    call   = (after) ? "append_vector, of itself"
                                     : "prepend_vector, of itself";
                    status = (after) ? d_container_code(
                                           d_ptr_vector_append_vector(c,
                                                                      c))
                                     : d_container_code(
                                           d_ptr_vector_prepend_vector(c,
                                                                       c));
                    cpp.insert((after) ? cpp.end() : cpp.begin(),
                               whole.begin(),
                               whole.end());
                    break;
                }
                case 9: case 10:
                {
                    const bool back = (random.below(2u) == 0u);
                    void*      out  = D_NULLPTR;

                    call     = (back) ? "pop_back" : "pop_front";
                    status   =
                        (back) ? d_container_code(d_ptr_vector_pop_back(c,
                                                                        &out))
                               : d_container_code(d_ptr_vector_pop_front(c,
                                                                         &out));
                    expected = (cpp.empty()) ? EMPTY : OK;

                    if (!cpp.empty())
                    {
                        ok = (out == ((back) ? cpp.back() : cpp.front()));
                        cpp.erase((back) ? (cpp.end() - 1) : cpp.begin());
                    }

                    break;
                }
                case 11: case 12:
                {
                    void* out = D_NULLPTR;

                    call     = "remove";
                    status   = d_container_code(d_ptr_vector_remove(c,
                                                                    from,
                                                                    &out));
                    expected = (has) ? OK : RANGE;

                    if (has)
                    {
                        ok = (out == cpp[start]);
                        cpp.erase(at(start));
                    }

                    break;
                }
                case 13:
                    call     = "erase_through";
                    status   = d_container_code(d_ptr_vector_erase_through(c,
                                                                           from,
                                                                           to));
                    expected = ( (both) &&
                                 (start <= end) ) ? OK : RANGE;

                    if (expected == OK)
                    {
                        cpp.erase(at(start),
                                  at(end + 1u));
                    }

                    break;
                case 14:
                    call     = "swap";
                    status   = d_container_code(d_ptr_vector_swap(c,
                                                                  from,
                                                                  to));
                    expected = (both) ? OK : RANGE;

                    if (both)
                    {
                        std::swap(cpp[start],
                                  cpp[end]);
                    }

                    break;
                case 15:
                {
                    const std::size_t wanted = random.below(size + 6u);
                    const bool        fill   = (random.below(2u) == 0u);

                    call   = (fill) ? "resize_fill" : "resize";
                    status = (fill)
                             ? d_container_code(d_ptr_vector_resize_fill(c,
                                                                         wanted,
                                                                         value))
                             : d_container_code(d_ptr_vector_resize(c,
                                                                    wanted));
                    cpp.resize(wanted,
                               (fill) ? value : D_NULLPTR);
                    break;
                }
                case 16:
                    call   = "reverse";
                    status = d_container_code(d_ptr_vector_reverse(c));
                    std::reverse(cpp.begin(),
                                 cpp.end());
                    break;
                default:
                {
                    struct dj_ptr_vector* copy = D_NULLPTR;

                    call   = "new_copy";
                    status = d_container_code(d_ptr_vector_new_copy(c,
                                                                    &copy));
                    d_ptr_vector_free(c);
                    c      = copy;
                    status = d_container_code(d_ptr_vector_shrink_to_fit(c));
                    break;
                }
            }

            ok = told("ptr_vector",
                      call,
                      _seed,
                      step,
                      status,
                      expected,
                      ( (ok) &&
                        (same_elements<void*>(c->elements,
                                              c->count,
                                              cpp)) ));

            std::size_t where = 0;
            const auto  first = std::find(cpp.begin(),
                                          cpp.end(),
                                          value);

            status = d_container_code(d_ptr_vector_find_ptr(c,
                                                            value,
                                                            &where));

            if ( (status != ((first == cpp.end()) ? NO : OK)) ||
                 ( (status == OK) &&
                   (where != static_cast<std::size_t>(first - cpp.begin())) ) )
            {
                std::printf("  ptr_vector, seed %u, step %u: find_ptr\n",
                            _seed,
                            step);
                ok = false;
            }
        }

        d_ptr_vector_free(c);

        return ok;
    }

    //==========================================================================
    // 3.  THE ARRAY
    //==========================================================================

    // array_script
    //   function: one random script on a dj_array and a std::vector; whether
    // they agreed throughout.
    template<typename Type>
    bool
    array_script(
        unsigned _seed
    )
    {
        const std::size_t width  = sizeof(Type);
        DRandom           random = { std::mt19937(_seed) };
        std::vector<Type> cpp    = random.elements<Type>(5u);
        struct dj_array*  c      = D_NULLPTR;
        bool              ok     = true;

        if (d_container_code(d_array_new_from_arr(width,
                                                  cpp.data(),
                                                  cpp.size(),
                                                  &c)) != OK)
        {
            return false;
        }

        for (unsigned step = 0;
             ( (ok) &&
               (step < 160u) );
             ++step)
        {
            const std::vector<Type> some  = random.elements<Type>(4u);
            const Type              value =
                make<Type>(static_cast<unsigned>(random.below(9u)));
            const std::size_t       size  = cpp.size();
            const dj_index          from  = random.index(size);
            const dj_index          to    = random.index(size);
            const std::size_t       start = place(from,
                                                  size);
            const std::size_t       end   = place(to,
                                                  size);
            const bool              both  = ( (start != NOWHERE)  &&
                                              (start < size)      &&
                                              (end != NOWHERE)    &&
                                              (end < size) );
            const std::size_t       own   = random.below(size + 1u);
            const bool              given = ( (own < size) &&
                                              (random.below(3u) == 0u) );
            const std::size_t       much  = random.below(size + 1u);
            const char*             call     = "";
            int                     status   = OK;
            int                     expected = OK;
            const void* const       source   = (given)
                ? static_cast<const Type*>(c->elements) + own
                : &value;
            const Type              added    = (given) ? cpp[own] : value;
            const void* const       sources  = (given)
                ? static_cast<const Type*>(c->elements) + own
                : some.data();
            const std::vector<Type> all      = (given)
                ? std::vector<Type>(cpp.begin() +
                                        static_cast<std::ptrdiff_t>(own),
                                    cpp.end())
                : some;

            const auto at = [&cpp](std::size_t _place)
            {
                return cpp.begin() + static_cast<std::ptrdiff_t>(_place);
            };

            if (size > 60u)
            {
                ok = (d_container_code(d_array_resize_amount(c,
                                                             width,
                                                             -50)) == OK);
                cpp.resize(size - 50u,
                           value);
                continue;
            }

            switch (random.below(19u))
            {
                case 18:
                {
                    // half as many, or half as many again
                    const double by = (random.below(2u) == 0u) ? 0.5 : 1.5;

                    call   = "resize_factor";
                    status = d_container_code(d_array_resize_factor(c,
                                                                    width,
                                                                    by));
                    cpp.resize(c->count,
                               make<Type>(0u));
                    ok     = ( (static_cast<double>(c->count) + 1.0 >
                                static_cast<double>(size) * by) &&
                               (static_cast<double>(c->count) - 1.0 <
                                static_cast<double>(size) * by) );
                    break;
                }
                case 0:
                    call   = "append_element";
                    status = d_container_code(d_array_append_element(c,
                                                                     width,
                                                                     source));
                    cpp.push_back(added);
                    break;
                case 1:
                    if (all.empty())
                    {
                        continue;
                    }

                    call   = "append_elements";
                    status =
                        d_container_code(d_array_append_elements(c,
                                                                 width,
                                                                 sources,
                                                                 all.size()));
                    cpp.insert(cpp.end(),
                               all.begin(),
                               all.end());
                    break;
                case 2:
                    call   = "prepend_element";
                    status = d_container_code(d_array_prepend_element(c,
                                                                      width,
                                                                      source));
                    cpp.insert(cpp.begin(),
                               added);
                    break;
                case 3:
                    if (all.empty())
                    {
                        continue;
                    }

                    call   = "prepend_elements";
                    status =
                        d_container_code(d_array_prepend_elements(c,
                                                                  width,
                                                                  sources,
                                                                  all.size()));
                    cpp.insert(cpp.begin(),
                               all.begin(),
                               all.end());
                    break;
                case 4: case 5:
                    call     = "insert_element";
                    status   = d_container_code(d_array_insert_element(c,
                                                                       width,
                                                                       source,
                                                                       from));
                    expected = (start == NOWHERE) ? RANGE : OK;

                    if (expected == OK)
                    {
                        cpp.insert(at(start),
                                   added);
                    }

                    break;
                case 6: case 7:
                    if (all.empty())
                    {
                        continue;
                    }

                    call     = "insert_elements";
                    status   =
                        d_container_code(d_array_insert_elements(c,
                                                                 width,
                                                                 sources,
                                                                 all.size(),
                                                                 from));
                    expected = (start == NOWHERE) ? RANGE : OK;

                    if (expected == OK)
                    {
                        cpp.insert(at(start),
                                   all.begin(),
                                   all.end());
                    }

                    break;
                case 8:
                {
                    const std::vector<Type> whole = cpp;

                    if (whole.empty())
                    {
                        continue;
                    }

                    call     = "insert_array, of itself";
                    status   = d_container_code(d_array_insert_array(c,
                                                                     width,
                                                                     c,
                                                                     from));
                    expected = (start == NOWHERE) ? RANGE : OK;

                    if (expected == OK)
                    {
                        cpp.insert(at(start),
                                   whole.begin(),
                                   whole.end());
                    }

                    break;
                }
                case 9:
                    call   = "reverse";
                    status = d_container_code(d_array_reverse(c,
                                                              width));
                    std::reverse(cpp.begin(),
                                 cpp.end());
                    break;
                case 10:
                    call   = "shift_left_circular";
                    status =
                        d_container_code(d_array_shift_left_circular(c,
                                                                     width,
                                                                     much));
                    std::rotate(cpp.begin(),
                                at(much),
                                cpp.end());
                    break;
                case 11:
                    call   = "shift_right_circular";
                    status =
                        d_container_code(d_array_shift_right_circular(c,
                                                                      width,
                                                                      much));
                    std::rotate(cpp.begin(),
                                at(size - much),
                                cpp.end());
                    break;
                case 12: case 13:
                {
                    // what is shifted out is lost. The places it leaves keep
                    // what they held, as std::shift_left lets them. Not all of
                    // it can be shifted out
                    const bool              left = (random.below(2u) == 0u);
                    const std::vector<Type> was  = cpp;

                    call     = (left) ? "shift_left" : "shift_right";
                    status   =
                        (left) ? d_container_code(d_array_shift_left(c,
                                                                     width,
                                                                     much))
                               : d_container_code(d_array_shift_right(c,
                                                                      width,
                                                                      much));
                    expected = ( (much > 0u) &&
                                 (much == size) ) ? RANGE : OK;

                    if (expected == OK)
                    {
                        for (std::size_t i = much; i < size; ++i)
                        {
                            cpp[(left) ? (i - much) : i] =
                                was[(left) ? i : (i - much)];
                        }
                    }

                    break;
                }
                case 14:
                    call = "sort";
                    d_array_sort(c,
                                 width,
                                 order<Type>);
                    std::sort(cpp.begin(),
                              cpp.end());
                    break;
                case 15:
                    call     = "resize_amount";
                    status   = d_container_code(
                        d_array_resize_amount(c,
                                              width,
                                              static_cast<ssize_t>(from)));
                    expected = ( (from < 0) &&
                                 (static_cast<std::size_t>(-from) > size) )
                                   ? RANGE
                                   : OK;

                    if (expected == OK)
                    {
                        cpp.resize(static_cast<std::size_t>(
                                       static_cast<dj_index>(size) + from),
                                   make<Type>(0u));
                    }

                    break;
                case 16:
                {
                    // a copy of a range, its last element included, either way
                    struct dj_array* part = D_NULLPTR;
                    const bool       back = (random.below(2u) == 0u);

                    call     = (back) ? "new_copy_through_reverse"
                                      : "new_copy_through";
                    status   =
                        (back)
                 ? d_container_code(d_array_new_copy_through_reverse(c,
                                                                     width,
                                                                     from,
                                                                     to,
                                                                     &part))
                 : d_container_code(d_array_new_copy_through(c,
                                                             width,
                                                             from,
                                                             to,
                                                             &part));
                    expected = ( (both) &&
                                 (start <= end) ) ? OK : RANGE;

                    if (expected == OK)
                    {
                        cpp = std::vector<Type>(at(start),
                                                at(end + 1u));

                        if (back)
                        {
                            std::reverse(cpp.begin(),
                                         cpp.end());
                        }
                    }

                    if (part)
                    {
                        d_array_free(c);
                        c = part;
                    }

                    break;
                }
                default:
                {
                    // from an element to the end, either way
                    struct dj_array* part = D_NULLPTR;
                    const bool       back = (random.below(2u) == 0u);

                    call     = (back) ? "new_slice_reverse" : "new_slice";
                    status   = (back)
                        ? d_container_code(d_array_new_slice_reverse(c,
                                                                     width,
                                                                     from,
                                                                     &part))
                        : d_container_code(d_array_new_slice(c,
                                                             width,
                                                             from,
                                                             &part));
                    expected = (start == NOWHERE) ? RANGE : OK;

                    if (expected == OK)
                    {
                        cpp.erase(cpp.begin(),
                                  at(start));

                        if (back)
                        {
                            std::reverse(cpp.begin(),
                                         cpp.end());
                        }
                    }

                    if (part)
                    {
                        d_array_free(c);
                        c = part;
                    }

                    break;
                }
            }

            ok = told("array",
                      call,
                      _seed,
                      step,
                      status,
                      expected,
                      ( (ok) &&
                        (same_elements<Type>(c->elements,
                                             c->count,
                                             cpp)) ));

            std::size_t where = 0;
            const auto  first = std::find(cpp.begin(),
                                          cpp.end(),
                                          value);

            status = d_container_code(d_array_find(c,
                                                   width,
                                                   &value,
                                                   &where));

            if ( (status != ((first == cpp.end()) ? NO : OK)) ||
                 ( (status == OK) &&
                   (where != static_cast<std::size_t>(first - cpp.begin())) ) )
            {
                std::printf("  array, seed %u, step %u: find\n",
                            _seed,
                            step);
                ok = false;
            }
        }

        d_array_free(c);

        return ok;
    }

    //==========================================================================
    // 4.  THE ARRAY OF POINTERS
    //==========================================================================

    // ptr_array_script
    //   function: one random script on a dj_ptr_array and a std::vector of
    // pointers; whether they agreed throughout.
    bool
    ptr_array_script(
        unsigned _seed
    )
    {
        static int VALUES[9] = { 0, 1, 2, 3, 4, 5, 6, 7, 8 };

        DRandom              random = { std::mt19937(_seed) };
        std::vector<void*>   cpp;
        struct dj_ptr_array* c      = D_NULLPTR;
        bool                 ok     = true;

        if (d_container_code(d_ptr_array_new(0u,
                                             &c)) != OK)
        {
            return false;
        }

        for (unsigned step = 0;
             ( (ok) &&
               (step < 160u) );
             ++step)
        {
            const std::size_t  size  = cpp.size();
            const dj_index     from  = random.index(size);
            const dj_index     to    = random.index(size);
            const std::size_t  start = place(from,
                                             size);
            const std::size_t  end   = place(to,
                                             size);
            const bool         both  = ( (start != NOWHERE)  &&
                                         (start < size)      &&
                                         (end != NOWHERE)    &&
                                         (end < size) );
            void* const        value = &VALUES[random.below(9u)];
            const std::size_t  own   = random.below(size + 1u);
            const bool         given = ( (own < size) &&
                                         (random.below(3u) == 0u) );
            std::vector<void*> all;
            const char*        call     = "";
            int                status   = OK;
            int                expected = OK;

            for (std::size_t i = random.below(5u); i > 0u; --i)
            {
                all.push_back(&VALUES[random.below(9u)]);
            }

            const std::vector<void*> others = all;

            // its own pointers from one on, or others
            if (given)
            {
                all.assign(cpp.begin() + static_cast<std::ptrdiff_t>(own),
                           cpp.end());
            }

            const void** const sources = const_cast<const void**>(
                (given) ? (c->elements + own) : others.data());

            const auto at = [&cpp](std::size_t _place)
            {
                return cpp.begin() + static_cast<std::ptrdiff_t>(_place);
            };

            switch ((size > 60u) ? 9u : random.below(12u))
            {
                case 0:
                    call   = "append_element";
                    status =
                        d_container_code(d_ptr_array_append_element(c,
                                                                    value));
                    cpp.push_back(value);
                    break;
                case 1:
                    call   = "prepend_element";
                    status =
                        d_container_code(d_ptr_array_prepend_element(c,
                                                                     value));
                    cpp.insert(cpp.begin(),
                               value);
                    break;
                case 2:
                    call     = "insert_element";
                    status   =
                        d_container_code(d_ptr_array_insert_element(c,
                                                                    value,
                                                                    from));
                    expected = (start == NOWHERE) ? RANGE : OK;

                    if (expected == OK)
                    {
                        cpp.insert(at(start),
                                   value);
                    }

                    break;
                case 3:
                    call   = "append_elements";
                    status = d_container_code(
                                 d_ptr_array_append_elements(c,
                                                             sources,
                                                             all.size()));
                    cpp.insert(cpp.end(),
                               all.begin(),
                               all.end());
                    break;
                case 4:
                    call   = "prepend_elements";
                    status = d_container_code(
                                 d_ptr_array_prepend_elements(c,
                                                              sources,
                                                              all.size()));
                    cpp.insert(cpp.begin(),
                               all.begin(),
                               all.end());
                    break;
                case 5:
                    call     = "insert_elements";
                    status   =
                        d_container_code(d_ptr_array_insert_elements(c,
                                                                     sources,
                                                                     all.size(),
                                                                     from));
                    expected = ( (start == NOWHERE) &&
                                 (!all.empty()) ) ? RANGE
                                                  : OK;

                    if ( (expected == OK) &&
                         (start != NOWHERE) )
                    {
                        cpp.insert(at(start),
                                   all.begin(),
                                   all.end());
                    }

                    break;
                case 6:
                {
                    const std::vector<void*> whole = cpp;
                    const std::size_t        which = random.below(3u);
                    const std::size_t        into  = (which == 0u)
                        ? size
                        : ((which == 1u) ? 0u : start);

                    if (whole.empty())
                    {
                        continue;
                    }

                    call     = "itself appended, prepended or inserted";
                    status   =
                        (which == 0u)
                 ? d_container_code(d_ptr_array_append_array(c,
                                                             c))
                 : ((which == 1u)
                        ? d_container_code(d_ptr_array_prepend_array(c,
                                                                     c))
                        : d_container_code(d_ptr_array_insert_array(c,
                                                                    c,
                                                                    from)));
                    expected = (into == NOWHERE) ? RANGE : OK;

                    if (expected == OK)
                    {
                        cpp.insert(at(into),
                                   whole.begin(),
                                   whole.end());
                    }

                    break;
                }
                case 7:
                    call   = "reverse";
                    status = d_container_code(d_ptr_array_reverse(c));
                    std::reverse(cpp.begin(),
                                 cpp.end());
                    break;
                case 8:
                    call     = "resize_amount";
                    status   = d_container_code(
                        d_ptr_array_resize_amount(c,
                                                  static_cast<ssize_t>(from)));
                    expected = ( (from < 0) &&
                                 (static_cast<std::size_t>(-from) > size) )
                                   ? RANGE
                                   : OK;

                    if (expected == OK)
                    {
                        cpp.resize(static_cast<std::size_t>(
                                       static_cast<dj_index>(size) + from),
                                   D_NULLPTR);
                    }

                    break;
                case 9:
                {
                    // half as many, or half as many again
                    const double by = ( (size > 30u) ||
                                        (random.below(2u) == 0u) ) ? 0.5 : 1.5;

                    call   = "resize_factor";
                    status = d_container_code(d_ptr_array_resize_factor(c,
                                                                        by));
                    cpp.resize(c->count,
                               D_NULLPTR);
                    ok     = ( (static_cast<double>(c->count) + 1.0 >
                                static_cast<double>(size) * by) &&
                               (static_cast<double>(c->count) - 1.0 <
                                static_cast<double>(size) * by) );
                    break;
                }
                case 10:
                {
                    struct dj_ptr_array* part = D_NULLPTR;

                    call     = "new_slice_through";
                    status   =
                        d_container_code(d_ptr_array_new_slice_through(c,
                                                                       from,
                                                                       to,
                                                                       &part));
                    expected = ( (both) &&
                                 (start <= end) ) ? OK : RANGE;

                    if (expected == OK)
                    {
                        cpp = std::vector<void*>(at(start),
                                                 at(end + 1u));
                    }

                    if (part)
                    {
                        d_ptr_array_free(c);
                        c = part;
                    }

                    break;
                }
                default:
                {
                    struct dj_ptr_array* copy = D_NULLPTR;

                    call   = "new_copy";
                    status = d_container_code(d_ptr_array_new_copy(c,
                                                                   &copy));
                    d_ptr_array_free(c);
                    c = copy;
                    break;
                }
            }

            ok = told("ptr_array",
                      call,
                      _seed,
                      step,
                      status,
                      expected,
                      ( (ok) &&
                        (same_elements<void*>(c->elements,
                                              c->count,
                                              cpp)) ));

            std::size_t where = 0;
            const auto  first = std::find(cpp.begin(),
                                          cpp.end(),
                                          value);

            status = d_container_code(d_ptr_array_find(c,
                                                       value,
                                                       &where));

            if ( (status != ((first == cpp.end()) ? NO : OK)) ||
                 ( (status == OK) &&
                   (where != static_cast<std::size_t>(first - cpp.begin())) ) )
            {
                std::printf("  ptr_array, seed %u, step %u: find\n",
                            _seed,
                            step);
                ok = false;
            }
        }

        d_ptr_array_free(c);

        return ok;
    }

    //==========================================================================
    // 5.  THE CIRCULAR ARRAY
    //==========================================================================

    // circular_script
    //   function: one random script on a dj_circular_array and a std::deque
    // kept to its capacity; whether they agreed throughout.
    template<typename Type>
    bool
    circular_script(
        unsigned _seed
    )
    {
        DRandom                   random = { std::mt19937(_seed) };
        const std::size_t         room   = 1u + random.below(9u);
        std::deque<Type>          cpp;
        struct dj_circular_array* c      = D_NULLPTR;
        bool                      ok     = true;

        if (d_container_code(d_circular_array_new(room,
                                                  sizeof(Type),
                                                  &c)) != OK)
        {
            return false;
        }

        for (unsigned step = 0;
             ( (ok) &&
               (step < 200u) );
             ++step)
        {
            const std::vector<Type> some  = random.elements<Type>(room + 2u);
            const Type              value =
                make<Type>(static_cast<unsigned>(random.below(9u)));
            const std::size_t       size  = cpp.size();
            const dj_index          from  = random.index(size);
            const dj_index          to    = random.index(size);
            const std::size_t       start = place(from,
                                                  size);
            const std::size_t       end   = place(to,
                                                  size);
            const bool              has   = ( (start != NOWHERE) &&
                                              (start < size) );
            const bool              both  = ( (has)             &&
                                              (end != NOWHERE)  &&
                                              (end < size) );
            const bool              full  = (size == room);
            const char*             call     = "";
            int                     status   = OK;
            int                     expected = OK;

            switch (random.below(18u))
            {
                case 0: case 1:
                    call     = "push_back";
                    status   =
                        d_container_code(d_circular_array_push_back(c,
                                                                    &value));
                    expected = (full) ? FULL : OK;

                    if (!full)
                    {
                        cpp.push_back(value);
                    }

                    break;
                case 2:
                    call     = "push_front";
                    status   =
                        d_container_code(d_circular_array_push_front(c,
                                                                     &value));
                    expected = (full) ? FULL : OK;

                    if (!full)
                    {
                        cpp.push_front(value);
                    }

                    break;
                case 3:
                    call     = "push_all";
                    status   = d_container_code(
                                   d_circular_array_push_all(c,
                                                             some.data(),
                                                             some.size()));
                    expected = (size + some.size() > room) ? FULL : OK;

                    if (expected == OK)
                    {
                        cpp.insert(cpp.end(),
                                   some.begin(),
                                   some.end());
                    }

                    break;
                case 4:
                    call     = "push_all_front";
                    status   = d_container_code(
                        d_circular_array_push_all_front(c,
                                                        some.data(),
                                                        some.size()));
                    expected = (size + some.size() > room) ? FULL : OK;

                    if (expected == OK)
                    {
                        cpp.insert(cpp.begin(),
                                   some.begin(),
                                   some.end());
                    }

                    break;
                case 5:
                    // the oldest is dropped
                    call     = "push_overwrite";
                    status   = d_container_code(
                                   d_circular_array_push_overwrite(c,
                                                                   &value));
                    expected = (full) ? D_CONTAINER_STATUS_OVERWRITTEN : OK;
                    cpp.push_back(value);

                    if (full)
                    {
                        cpp.pop_front();
                    }

                    break;
                case 6:
                    // the newest is dropped
                    call     = "push_front_overwrite";
                    status   = d_container_code(
                        d_circular_array_push_front_overwrite(c,
                                                              &value));
                    expected = (full) ? D_CONTAINER_STATUS_OVERWRITTEN : OK;
                    cpp.push_front(value);

                    if (full)
                    {
                        cpp.pop_back();
                    }

                    break;
                case 7:
                    call     = "push_all_overwrite";
                    status   = d_container_code(
                        d_circular_array_push_all_overwrite(c,
                                                            some.data(),
                                                            some.size()));
                    expected = (size + some.size() > room)
                                   ? D_CONTAINER_STATUS_OVERWRITTEN
                                   : OK;
                    cpp.insert(cpp.end(),
                               some.begin(),
                               some.end());

                    while (cpp.size() > room)
                    {
                        cpp.pop_front();
                    }
                    break;
                case 8: case 9:
                {
                    const bool  back = (random.below(2u) == 0u);
                    const bool  to_a = (random.below(2u) == 0u);
                    Type        out  = value;
                    void*       gone = D_NULLPTR;

                    call     = (back) ? "pop_back" : "pop_front";
                    status   = (to_a)
                        ? ((back) ? d_container_code(
                                        d_circular_array_pop_back_to(c,
                                                                     &out))
                                  : d_container_code(
                                        d_circular_array_pop_front_to(c,
                                                                      &out)))
                        : ((back) ? d_container_code(
                                        d_circular_array_pop_back(c,
                                                                  &gone))
                                  : d_container_code(
                                        d_circular_array_pop_front(c,
                                                                   &gone)));
                    expected = (cpp.empty()) ? EMPTY : OK;

                    if (!cpp.empty())
                    {
                        const Type went = (back) ? cpp.back() : cpp.front();

                        ok = (went == ((to_a)
                                       ? out
                                       : *static_cast<const Type*>(gone)));

                        if (back)
                        {
                            cpp.pop_back();
                        }
                        else
                        {
                            cpp.pop_front();
                        }
                    }

                    break;
                }
                case 10:
                    call     = "set";
                    status   = d_container_code(d_circular_array_set(c,
                                                                     from,
                                                                     &value));
                    expected = (has) ? OK : RANGE;

                    if (has)
                    {
                        cpp[start] = value;
                    }

                    break;
                case 11:
                    call     = "swap";
                    status   = d_container_code(d_circular_array_swap(c,
                                                                      from,
                                                                      to));
                    expected = (both) ? OK : RANGE;

                    if (both)
                    {
                        std::swap(cpp[start],
                                  cpp[end]);
                    }

                    break;
                case 12:
                {
                    // by more than there are, too
                    const bool        left = (random.below(2u) == 0u);
                    const std::size_t much = random.below(2u * room);

                    call   = (left) ? "rotate_left" : "rotate_right";
                    status = (left) ? d_container_code(
                                          d_circular_array_rotate_left(c,
                                                                       much))
                                    : d_container_code(
                                          d_circular_array_rotate_right(c,
                                                                        much));

                    if (size > 0u)
                    {
                        const std::size_t by = (left)
                            ? (much % size)
                            : ((size - (much % size)) % size);

                        std::rotate(cpp.begin(),
                                    cpp.begin() +
                                        static_cast<std::ptrdiff_t>(by),
                                    cpp.end());
                    }

                    break;
                }
                case 13:
                    call   = "reverse";
                    status = d_container_code(d_circular_array_reverse(c));
                    std::reverse(cpp.begin(),
                                 cpp.end());
                    break;
                case 14:
                    call = "sort";
                    d_circular_array_sort(c,
                                          order<Type>);
                    std::sort(cpp.begin(),
                              cpp.end());
                    break;
                case 15:
                    call   = "linearize";
                    status = d_container_code(d_circular_array_linearize(c));
                    ok     = ( (c->head == 0u) ||
                               (cpp.empty()) );
                    break;
                case 16:
                {
                    struct dj_circular_array* copy = D_NULLPTR;

                    call   = "new_copy";
                    status = d_container_code(d_circular_array_new_copy(c,
                                                                        &copy));
                    d_circular_array_free(c);
                    c = copy;
                    break;
                }
                default:
                    if (random.below(4u) == 0u)
                    {
                        call   = "clear";
                        status = d_container_code(d_circular_array_clear(c));
                        cpp.clear();
                    }
                    else if (random.below(6u) == 0u)
                    {
                        // all its room, not only the elements there are
                        call   = "fill";
                        status =
                            d_container_code(d_circular_array_fill(c,
                                                                   &value));
                        cpp.assign(room,
                                   value);
                    }

                    break;
            }

            // its elements, one by one and all at once
            bool  same   = ( (c->count == cpp.size()) &&
                             (d_circular_array_available_space(c) ==
                              room - cpp.size()) );
            void* linear = D_NULLPTR;

            for (std::size_t i = 0;
                 ( (same) &&
                   (i < cpp.size()) );
                 ++i)
            {
                void* element = D_NULLPTR;

                same = ( (d_container_code(
                              d_circular_array_get(c,
                                                   static_cast<dj_index>(i),
                                                   &element)) == OK) &&
                         (*static_cast<const Type*>(element) == cpp[i]) );
            }

            same = ( (same)                                                  &&
                     (d_container_code(
                          d_circular_array_to_linear_array(c,
                                                           &linear)) == OK)  &&
                     (same_elements<Type>(linear,
                                          cpp.size(),
                                          cpp)) );
            std::free(linear);

            ok = told("circular_array",
                      call,
                      _seed,
                      step,
                      status,
                      expected,
                      ( (ok) &&
                        (same) ));

            std::size_t where = 0;
            const auto  first = std::find(cpp.begin(),
                                          cpp.end(),
                                          value);
            const auto  last  = std::find(cpp.rbegin(),
                                          cpp.rend(),
                                          value);

            status = d_container_code(d_circular_array_find(c,
                                                            &value,
                                                            order<Type>,
                                                            &where));
            ok     = ( (ok)                                          &&
                       (status == ((first == cpp.end()) ? NO : OK))  &&
                       ( (status != OK) ||
                         (where == static_cast<std::size_t>(
                                       first - cpp.begin())) ) );
            status = d_container_code(d_circular_array_find_last(c,
                                                                 &value,
                                                                 order<Type>,
                                                                 &where));
            ok     = ( (ok)                                          &&
                       (status == ((last == cpp.rend()) ? NO : OK))  &&
                       ( (status != OK) ||
                         (where == static_cast<std::size_t>(
                                       (cpp.rend() - last) - 1)) )   &&
                       (d_circular_array_count_value(c,
                                                     &value,
                                                     order<Type>) ==
                        static_cast<std::size_t>(std::count(cpp.begin(),
                                                            cpp.end(),
                                                            value))) );

            if (!ok)
            {
                std::printf("  circular_array, seed %u, step %u: after %s\n",
                            _seed,
                            step,
                            call);
            }
        }

        d_circular_array_free(c);

        return ok;
    }

    // args_are
    //   function: whether every sequence made of two elements passed through
    // `...` holds them. What is passed is the element, or its address.
    template<typename _Type,
             typename _Arg>
    bool
    args_are(
        const _Type& _first,
        const _Type& _second,
        _Arg         _first_arg,
        _Arg         _second_arg
    )
    {
        const _Type               cpp[2]   = { _first, _second };
        const std::size_t         size     = sizeof(_Type);
        struct dj_array*          array    = D_NULLPTR;
        struct dj_array_s*        array_s  = D_NULLPTR;
        struct dj_vector*         vector   = D_NULLPTR;
        struct dj_circular_array* circular = D_NULLPTR;

        // the same elements, one after the other
        const auto same = [&](std::size_t _count,
                              const void* _elements)
        {
            const _Type* const elements = static_cast<const _Type*>(_elements);

            return ( (_count == 2u)           &&
                     (elements[0] == cpp[0])  &&
                     (elements[1] == cpp[1]) );
        };

        const bool ok =
            ( (d_container_code(d_array_new_from_args(size,
                                                      2u,
                                                      &array,
                                                      _first_arg,
                                                      _second_arg)) ==
               D_CONTAINER_STATUS_OK)    &&
              (same(array->count,
                    array->elements))    &&
              (d_container_code(d_array_s_new_from_args(size,
                                                        2u,
                                                        &array_s,
                                                        _first_arg,
                                                        _second_arg)) ==
               D_CONTAINER_STATUS_OK)    &&
              (same(array_s->count,
                    array_s->elements))  &&
              (d_container_code(d_vector_new_from_args(size,
                                                       2u,
                                                       &vector,
                                                       _first_arg,
                                                       _second_arg)) ==
               D_CONTAINER_STATUS_OK)    &&
              (same(vector->count,
                    vector->elements))   &&
              (d_container_code(d_circular_array_new_from_args(3u,
                                                               size,
                                                               2u,
                                                               &circular,
                                                               _first_arg,
                                                               _second_arg)) ==
               D_CONTAINER_STATUS_OK)    &&
              (same(circular->count,
                    circular->elements)) );

        d_array_free(array);
        d_array_s_free(array_s);
        d_vector_free(vector);
        d_circular_array_free(circular);

        return ok;
    }

    // args_are
    //   function: two elements passed as themselves, so that what is passed is
    // what is held.
    template<typename _Type>
    bool
    args_are(
        _Type _first,
        _Type _second
    )
    {
        return args_are(_first,
                        _second,
                        _first,
                        _second);
    }
}

/*
tests_sequence_parity_buffer_common
  The functions the buffers share, on elements in storage of a fixed size, held
to a std::vector.
  Tests the following:
  - elements put in anywhere, its own among them, or refused where there is no
    room
  - elements taken out
*/
static
bool
tests_sequence_parity_buffer_common()
{
    constexpr std::size_t ROOM = 24u;

    DRandom          random = { std::mt19937(7u) };
    std::vector<int> cpp;
    int              c[ROOM];  // filled before it is read
    std::size_t      count  = 0;

    for (unsigned step = 0; step < 20000u; ++step)
    {
        const std::vector<int> some  = random.elements<int>(4u);
        const std::size_t      size  = cpp.size();
        const std::size_t      at    = random.below(size + 3u);
        const std::size_t      own   = random.below(size + 1u);
        const bool             given = ( (own < size) &&
                                         (random.below(2u) == 0u) );
        const std::size_t      much  = (given)
            ? (1u + random.below(size - own))
            : some.size();
        const int* const       from  = (given) ? (c + own) : some.data();
        const std::vector<int> all(from,
                                   from + much);
        const std::ptrdiff_t   place = static_cast<std::ptrdiff_t>(at);
        const char*            call     = "";
        int                    status   = OK;
        int                    expected = (size + much > ROOM) ? FULL : OK;

        switch (random.below(5u))
        {
            case 0:
                call   = "append_data";
                status =
                    d_container_code(d_buffer_common_append_data(c,
                                                                 &count,
                                                                 ROOM,
                                                                 sizeof(int),
                                                                 from,
                                                                 much));

                if (expected == OK)
                {
                    cpp.insert(cpp.end(),
                               all.begin(),
                               all.end());
                }

                break;
            case 1:
                call   = "prepend_data";
                status =
                    d_container_code(d_buffer_common_prepend_data(c,
                                                                  &count,
                                                                  ROOM,
                                                                  sizeof(int),
                                                                  from,
                                                                  much));

                if (expected == OK)
                {
                    cpp.insert(cpp.begin(),
                               all.begin(),
                               all.end());
                }

                break;
            case 2:
                call     = "insert_data";
                status   = d_container_code(
                    d_buffer_common_insert_data(c,
                                                &count,
                                                ROOM,
                                                sizeof(int),
                                                from,
                                                much,
                                                static_cast<dj_index>(at)));
                expected = (at > size) ? RANGE : expected;

                if (expected == OK)
                {
                    cpp.insert(cpp.begin() + place,
                               all.begin(),
                               all.end());
                }

                break;
            case 3:
            {
                const int one = (much > 0u) ? *from : 3;

                call     = "insert_element";
                status   = d_container_code(
                    d_buffer_common_insert_element(c,
                                                   &count,
                                                   ROOM,
                                                   sizeof(int),
                                                   (much > 0u) ? from : &one,
                                                   static_cast<dj_index>(at)));
                expected = (at > size) ? RANGE : ((size == ROOM) ? FULL : OK);

                if (expected == OK)
                {
                    cpp.insert(cpp.begin() + place,
                               one);
                }

                break;
            }
            default:
                call     = "remove_element";
                status   = d_container_code(
                    d_buffer_common_remove_element(c,
                                                   &count,
                                                   sizeof(int),
                                                   static_cast<dj_index>(at)));
                expected = (at < size) ? OK : RANGE;

                if (at < size)
                {
                    cpp.erase(cpp.begin() + place);
                }

                break;
        }

        D_TEST_REQUIRE(told("buffer_common",
                            call,
                            7u,
                            step,
                            status,
                            expected,
                            same_elements<int>(c,
                                               count,
                                               cpp)));
    }

    return true;
}

/*
tests_sequence_parity_vector
  Runs a dj_vector and a std::vector through 240 random scripts.
  Tests the following:
  - every call that changes it, with indexes from both ends and outside it, and
    with elements of its own to put in
  - what is found in it, and where
*/
static
bool
tests_sequence_parity_vector()
{
    for (unsigned seed = 1; seed <= 80u; ++seed)
    {
        D_TEST_REQUIRE(vector_script<unsigned char>(seed));
        D_TEST_REQUIRE(vector_script<int>(seed));
        D_TEST_REQUIRE(vector_script<DTriple>(seed));
    }

    return true;
}

/*
tests_sequence_parity_ptr_vector
  Runs a dj_ptr_vector and a std::vector of pointers through 120 random scripts.
  Tests the following:
  - every call that changes it, with ranges of its own to put in
*/
static
bool
tests_sequence_parity_ptr_vector()
{
    for (unsigned seed = 1; seed <= 120u; ++seed)
    {
        D_TEST_REQUIRE(ptr_vector_script(seed));
    }

    return true;
}

/*
tests_sequence_parity_array
  Runs a dj_array and a std::vector through 240 random scripts.
  Tests the following:
  - every call that changes it, or takes a part of it, either way round
*/
static
bool
tests_sequence_parity_array()
{
    for (unsigned seed = 1; seed <= 80u; ++seed)
    {
        D_TEST_REQUIRE(array_script<unsigned char>(seed));
        D_TEST_REQUIRE(array_script<int>(seed));
        D_TEST_REQUIRE(array_script<DTriple>(seed));
    }

    return true;
}

/*
tests_sequence_parity_ptr_array
  Runs a dj_ptr_array and a std::vector of pointers through 120 random scripts.
  Tests the following:
  - every call that changes it, with ranges of its own to put in
  - the storage there is after a resize, and NULL in what it has more
*/
static
bool
tests_sequence_parity_ptr_array()
{
    for (unsigned seed = 1; seed <= 120u; ++seed)
    {
        D_TEST_REQUIRE(ptr_array_script(seed));
    }

    return true;
}

/*
tests_sequence_parity_circular_array
  Runs a dj_circular_array and a std::deque, kept to the same length, through
240 random scripts.
  Tests the following:
  - pushes at both ends, one and many, refused or overwriting where it is full
  - every other call that changes it, wherever its head is
*/
static
bool
tests_sequence_parity_circular_array()
{
    for (unsigned seed = 1; seed <= 80u; ++seed)
    {
        D_TEST_REQUIRE(circular_script<unsigned char>(seed));
        D_TEST_REQUIRE(circular_script<int>(seed));
        D_TEST_REQUIRE(circular_script<DTriple>(seed));
    }

    return true;
}

/*
tests_sequence_parity_args
  Makes each of them from elements passed through `...`.
  Tests the following:
  - an element narrower than an int, which comes as one, is stored as itself on
    a machine of either byte order
  - an int, a pointer, and a wider element, which comes by its address
*/
static
bool
tests_sequence_parity_args()
{
    static const char text[] = "text";
    const DTriple     first  = { { 1, -2, 3 } };
    const DTriple     second = { { -4, 5, 6 } };

    D_TEST_REQUIRE(args_are<unsigned char>(0x01,
                                           0xFE));
    D_TEST_REQUIRE(args_are<signed char>(-3,
                                         0x7F));
    D_TEST_REQUIRE(args_are<bool>(true,
                                  false));
    D_TEST_REQUIRE(args_are<short>(-2,
                                   0x1234));
    D_TEST_REQUIRE(args_are<unsigned short>(0xFEDC,
                                            0x0001));
    D_TEST_REQUIRE(args_are<int>(-70000,
                                 0x12345678));
    D_TEST_REQUIRE(args_are<const char*>(text,
                                         text + 2));
    D_TEST_REQUIRE(args_are(first,
                            second,
                            &first,
                            &second));

    return true;
}

NS_END  // testing
NS_END  // djinterp

/*
main
  Runs the suite's cases over the command line's options; its status is the
harness's.
*/
int
main(
    int   _argc,
    char* _argv[]
)
{
    using namespace ::djinterp::testing;

    static const struct dj_test_case_spec ROWS[] =
    {
        D_TEST_CASE(tests_sequence_parity_buffer_common,
                    "elements in fixed storage and a std::vector"),
        D_TEST_CASE(tests_sequence_parity_vector,
                    "a dj_vector and a std::vector"),
        D_TEST_CASE(tests_sequence_parity_ptr_vector,
                    "a dj_ptr_vector and a std::vector of pointers"),
        D_TEST_CASE(tests_sequence_parity_array,
                    "a dj_array and a std::vector"),
        D_TEST_CASE(tests_sequence_parity_ptr_array,
                    "a dj_ptr_array and a std::vector of pointers"),
        D_TEST_CASE(tests_sequence_parity_circular_array,
                    "a dj_circular_array and a std::deque"),
        D_TEST_CASE(tests_sequence_parity_args,
                    "elements passed through `...`")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "sequences",
          "C's sequences and C++'s, step by step",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "sequences",
        "C's sequences against C++'s",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "sequence parity",
                              modules,
                              1);
}
