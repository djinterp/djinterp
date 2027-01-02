/*******************************************************************************
* djinterp [container]                       circular_array_mtx_parity_tests.cpp
*
*   The ring that holds a mutex against the ring that doesn't. Every call of
* dj_circular_array_mtx is dj_circular_array's with the lock held, so the same
* random calls are made to one of each and compared after every one. Then
* threads put numbers into one ring and take them out, with others reading it
* meanwhile: every number is to come out once, and each thread's in the order it
* put them in.
*   In DTest's C face, built at C++11, C++17 and C++23.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/cpp/container/parity/circular_array_mtx_parity_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <atomic>   // std::atomic
#include <cstddef>  // std::size_t
#include <cstdio>   // std::printf
#include <cstdlib>  // std::free, std::malloc
#include <cstring>  // std::memcmp
#include <random>   // std::mt19937
#include <thread>   // std::thread
#include <vector>   // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/c/container/array/circular_array.h"  // dj_circular_array
#include "../../../../../inc/djinterp/c/container/array/circular_array_mtx.h"  // dj_circular_array_mtx
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


NS_DJINTERP
NS_TESTING

namespace
{
    constexpr int OK = D_CONTAINER_STATUS_OK;

    // order
    //   function: a comparator of C's, for ints.
    int
    order(
        const void* _a,
        const void* _b
    )
    {
        const int a = *static_cast<const int*>(_a);
        const int b = *static_cast<const int*>(_b);

        return (a > b) - (a < b);
    }

    // seen
    //   what the visitors below were given, in turn. A visitor of C's takes the
    // element and nothing else.
    std::vector<int> seen;

    // see
    //   function: keeps the element it is shown.
    void
    see(
        void* _element
    )
    {
        seen.push_back(*static_cast<int*>(_element));

        return;
    }

    // numbers
    //   function: a few random numbers.
    std::vector<int>
    numbers(
        std::mt19937& _random,
        std::size_t   _most
    )
    {
        std::vector<int> out;

        for (std::size_t left = _random() % (_most + 1u); left > 0u; --left)
        {
            out.push_back(static_cast<int>(_random() % 9u));
        }

        return out;
    }

    // rings
    //   struct: one ring of each kind, made and freed together.
    struct rings
    {
        struct dj_circular_array_mtx* locked;
        struct dj_circular_array*     plain;
    };

    // drop
    //   function: frees both.
    void
    drop(
        rings& _rings
    )
    {
        d_circular_array_mtx_free(_rings.locked);
        d_circular_array_free(_rings.plain);
        _rings.locked = D_NULLPTR;
        _rings.plain  = D_NULLPTR;

        return;
    }

    // alike
    //   function: whether both hold the same, and say so by every call that
    // only reads.
    bool
    alike(
        const rings&  _rings,
        std::mt19937& _random
    )
    {
        struct dj_circular_array_mtx* const locked = _rings.locked;
        struct dj_circular_array* const     plain  = _rings.plain;
        const std::size_t                   count  =
            d_circular_array_count(plain);
        const int                           value  =
            static_cast<int>(_random() % 9u);
        const dj_index                      index  =
            static_cast<dj_index>(_random() % ((2u * count) + 5u)) -
            static_cast<dj_index>(count) - 2;
        void*                               a      = D_NULLPTR;
        void*                               b      = D_NULLPTR;

        // 1.  the counts
        bool ok = ( (d_circular_array_mtx_count(locked) == count)         &&
                    (d_circular_array_mtx_capacity(locked) ==
                     d_circular_array_capacity(plain))                    &&
                    (d_circular_array_mtx_available_space(locked) ==
                     d_circular_array_available_space(plain))             &&
                    (d_circular_array_mtx_element_size(locked) ==
                     d_circular_array_element_size(plain))                &&
                    (d_container_code(d_circular_array_mtx_is_empty(locked)) ==
                     d_container_code(d_circular_array_is_empty(plain)))  &&
                    (d_container_code(d_circular_array_mtx_is_full(locked)) ==
                     d_container_code(d_circular_array_is_full(plain))) );

        // 2.  all the elements, three ways
        ok = ( (ok)                                                      &&
               (d_container_code(d_circular_array_mtx_to_linear_array(locked,
                                                                      &a)) ==
                d_container_code(d_circular_array_to_linear_array(plain,
                                                                  &b)))  &&
               ( (count == 0u) ||
                 (std::memcmp(a,
                              b,
                              count * sizeof(int)) == 0) ) );

        std::vector<int> copied(count + 1u,
                                -1);

        ok = ( (ok)                                                      &&
               (d_container_code(
                    d_circular_array_mtx_copy_to(locked,
                                                 copied.data(),
                                                 copied.size())) == OK)  &&
               ( (count == 0u) ||
                 (std::memcmp(copied.data(),
                              b,
                              count * sizeof(int)) == 0) ) );

        seen.clear();
        d_circular_array_mtx_foreach(locked,
                                     see);

        const std::vector<int> forth = seen;

        seen.clear();
        d_circular_array_mtx_foreach_reverse(locked,
                                             see);

        const std::vector<int> back(seen.rbegin(),
                                    seen.rend());

        ok = ( (ok)             &&
               (forth == back)  &&
               (forth == std::vector<int>(copied.begin(),
                                          copied.end() - 1)) );

        std::free(a);
        std::free(b);

        // 3.  one of them, which the locked ring copies out
        int        out  = -1;
        void*      at   = D_NULLPTR;
        const auto same = [&ok, &out, &at](int _locked, int _plain)
        {
            ok = ( (ok)                 &&
                   (_locked == _plain)  &&
                   ( (_plain != OK) ||
                     (out == *static_cast<int*>(at)) ) );
        };
        int        got  = d_container_code(d_circular_array_mtx_get(locked,
                                                                    index,
                                                                    &out));

        same(got,
             d_container_code(d_circular_array_get(plain,
                                                   index,
                                                   &at)));
        got = d_container_code(d_circular_array_mtx_front(locked,
                                                          &out));
        same(got,
             d_container_code(d_circular_array_front(plain,
                                                     &at)));
        got = d_container_code(d_circular_array_mtx_back(locked,
                                                         &out));
        same(got,
             d_container_code(d_circular_array_back(plain,
                                                    &at)));
        got = d_container_code(d_circular_array_mtx_peek(locked,
                                                         &out));
        same(got,
             d_container_code(d_circular_array_peek(plain,
                                                    &at)));
        got = d_container_code(d_circular_array_mtx_peek_back(locked,
                                                              &out));
        same(got,
             d_container_code(d_circular_array_peek_back(plain,
                                                         &at)));

        // 4.  what is in it, and where
        std::size_t where_a = 0;
        std::size_t where_b = 0;

        ok = ( (ok)                                                      &&
               (d_container_code(d_circular_array_mtx_contains(locked,
                                                               &value,
                                                               order)) ==
                d_container_code(d_circular_array_contains(plain,
                                                           &value,
                                                           order)))      &&
               (d_container_code(d_circular_array_mtx_find(locked,
                                                           &value,
                                                           order,
                                                           &where_a)) ==
                d_container_code(d_circular_array_find(plain,
                                                       &value,
                                                       order,
                                                       &where_b)))       &&
               (where_a == where_b)                                      &&
               (d_container_code(d_circular_array_mtx_find_last(locked,
                                                                &value,
                                                                order,
                                                                &where_a)) ==
                d_container_code(d_circular_array_find_last(plain,
                                                            &value,
                                                            order,
                                                            &where_b)))  &&
               (where_a == where_b)                                      &&
               (d_circular_array_mtx_count_value(locked,
                                                 &value,
                                                 order) ==
                d_circular_array_count_value(plain,
                                             &value,
                                             order)) );

        // 5.  and the lock is free again after all of it
        ok = ( (ok) &&
               (d_circular_array_mtx_trylock(locked) == 0) );

        if (ok)
        {
            d_circular_array_mtx_unlock(locked);
        }

        return ok;
    }

    // script
    //   function: one random script on both rings; whether they agreed
    // throughout.
    bool
    script(
        unsigned _seed
    )
    {
        std::mt19937      random(_seed);
        const std::size_t room  = 1u + (random() % 9u);
        rings             both  = { D_NULLPTR, D_NULLPTR };
        bool              ok    = true;

        if ( (d_container_code(d_circular_array_mtx_new(room,
                                                        sizeof(int),
                                                        &both.locked)) !=
              OK) ||
             (d_container_code(d_circular_array_new(room,
                                                    sizeof(int),
                                                    &both.plain)) != OK) )
        {
            return false;
        }

        for (unsigned step = 0;
             ( (ok) &&
               (step < 160u) );
             ++step)
        {
            const std::vector<int> some   = numbers(random,
                                                    room + 2u);
            const int              value  = static_cast<int>(random() % 9u);
            const std::size_t      much   = random() % (2u * room);
            const dj_index         from   =
                static_cast<dj_index>(random() % 24u) - 12;
            const dj_index         to     =
                static_cast<dj_index>(random() % 24u) - 12;
            const unsigned         which  = random() % 21u;
            struct dj_circular_array_mtx* const x = both.locked;
            struct dj_circular_array* const     y = both.plain;
            int                                 a = OK;
            int                                 b = OK;
            int                                 p = -1;
            int                                 q = -1;

            switch (which)
            {
                case 0:
                    a = d_container_code(d_circular_array_mtx_push(x,
                                                                   &value));
                    b = d_container_code(d_circular_array_push(y,
                                                               &value));
                    break;
                case 1:
                    a = d_container_code(
                            d_circular_array_mtx_push_back(x,
                                                           &value));
                    b = d_container_code(d_circular_array_push_back(y,
                                                                    &value));
                    break;
                case 2:
                    a = d_container_code(
                            d_circular_array_mtx_push_front(x,
                                                            &value));
                    b = d_container_code(d_circular_array_push_front(y,
                                                                     &value));
                    break;
                case 3:
                    a = d_container_code(
                            d_circular_array_mtx_push_all(x,
                                                          some.data(),
                                                          some.size()));
                    b = d_container_code(
                            d_circular_array_push_all(y,
                                                      some.data(),
                                                      some.size()));
                    break;
                case 4:
                    a = d_container_code(
                            d_circular_array_mtx_push_all_front(x,
                                                                some.data(),
                                                                some.size()));
                    b = d_container_code(
                            d_circular_array_push_all_front(y,
                                                            some.data(),
                                                            some.size()));
                    break;
                case 5:
                    a = d_container_code(
                            d_circular_array_mtx_push_overwrite(x,
                                                                &value));
                    b = d_container_code(
                            d_circular_array_push_overwrite(y,
                                                            &value));
                    break;
                case 6:
                    a = d_container_code(
                            d_circular_array_mtx_push_front_overwrite(x,
                                                                      &value));
                    b = d_container_code(
                            d_circular_array_push_front_overwrite(y,
                                                                  &value));
                    break;
                case 7:
                    a = d_container_code(
                        d_circular_array_mtx_push_all_overwrite(x,
                                                                some.data(),
                                                                some.size()));
                    b = d_container_code(
                            d_circular_array_push_all_overwrite(y,
                                                                some.data(),
                                                                some.size()));
                    break;
                case 8:
                    a = d_container_code(d_circular_array_mtx_pop_to(x,
                                                                     &p));
                    b = d_container_code(d_circular_array_pop_to(y,
                                                                 &q));
                    break;
                case 9:
                    a = d_container_code(d_circular_array_mtx_pop_front_to(x,
                                                                           &p));
                    b = d_container_code(d_circular_array_pop_front_to(y,
                                                                       &q));
                    break;
                case 10:
                    a = d_container_code(d_circular_array_mtx_pop_back_to(x,
                                                                          &p));
                    b = d_container_code(d_circular_array_pop_back_to(y,
                                                                      &q));
                    break;
                case 11:
                    a = d_container_code(d_circular_array_mtx_set(x,
                                                                  from,
                                                                  &value));
                    b = d_container_code(d_circular_array_set(y,
                                                              from,
                                                              &value));
                    break;
                case 12:
                    a = d_container_code(d_circular_array_mtx_swap(x,
                                                                   from,
                                                                   to));
                    b = d_container_code(d_circular_array_swap(y,
                                                               from,
                                                               to));
                    break;
                case 13:
                    a = d_container_code(
                            d_circular_array_mtx_rotate_left(x,
                                                             much));
                    b = d_container_code(d_circular_array_rotate_left(y,
                                                                      much));
                    break;
                case 14:
                    a = d_container_code(
                            d_circular_array_mtx_rotate_right(x,
                                                              much));
                    b = d_container_code(d_circular_array_rotate_right(y,
                                                                       much));
                    break;
                case 15:
                    a = d_container_code(d_circular_array_mtx_reverse(x));
                    b = d_container_code(d_circular_array_reverse(y));
                    break;
                case 16:
                    d_circular_array_mtx_sort(x,
                                              order);
                    d_circular_array_sort(y,
                                          order);
                    break;
                case 17:
                    a = d_container_code(d_circular_array_mtx_linearize(x));
                    b = d_container_code(d_circular_array_linearize(y));
                    break;
                case 18:
                    if ((random() % 3u) == 0u)
                    {
                        a = d_container_code(d_circular_array_mtx_fill(x,
                                                                       &value));
                        b = d_container_code(d_circular_array_fill(y,
                                                                   &value));
                    }
                    else if ((random() % 2u) == 0u)
                    {
                        a = d_container_code(d_circular_array_mtx_clear(x));
                        b = d_container_code(d_circular_array_clear(y));
                    }

                    break;
                case 19:
                {
                    // a copy in each one's place, of its size or another
                    rings             copy  = { D_NULLPTR, D_NULLPTR };
                    const bool        sized = ((random() % 2u) == 0u);
                    const std::size_t size  =
                        d_circular_array_count(y) + (random() % 3u);

                    if ( (sized) &&
                         (size == 0u) )
                    {
                        break;
                    }

                    a = (sized)
                        ? d_container_code(
                            d_circular_array_mtx_new_copy_resized(x,
                                                                  size,
                                                                  &copy.locked))
                        : d_container_code(
                              d_circular_array_mtx_new_copy(x,
                                                            &copy.locked));
                    b = (sized)
                        ? d_container_code(
                              d_circular_array_new_copy_resized(y,
                                                                size,
                                                                &copy.plain))
                        : d_container_code(
                              d_circular_array_new_copy(y,
                                                        &copy.plain));
                    drop(both);
                    both = copy;
                    break;
                }
                default:
                {
                    // or rings made of an array's elements, or of one value
                    rings      made = { D_NULLPTR, D_NULLPTR };
                    const bool fill = ((random() % 2u) == 0u);

                    a = (fill)
                        ? d_container_code(
                              d_circular_array_mtx_new_fill(room,
                                                            sizeof(int),
                                                            &value,
                                                            &made.locked))
                        : d_container_code(
                              d_circular_array_mtx_new_from_arr(room + 2u,
                                                                sizeof(int),
                                                                some.data(),
                                                                some.size(),
                                                                &made.locked));
                    b = (fill)
                        ? d_container_code(
                              d_circular_array_new_fill(room,
                                                        sizeof(int),
                                                        &value,
                                                        &made.plain))
                        : d_container_code(
                              d_circular_array_new_from_arr(room + 2u,
                                                            sizeof(int),
                                                            some.data(),
                                                            some.size(),
                                                            &made.plain));
                    drop(both);
                    both = made;
                    break;
                }
            }

            ok = ( (a == b)       &&
                   (p == q)       &&
                   (both.locked)  &&
                   (both.plain)   &&
                   (alike(both,
                          random)) );

            if (!ok)
            {
                std::printf("  seed %u, step %u: call %u gave %d and %d\n",
                            _seed,
                            step,
                            which,
                            a,
                            b);
            }
        }

        drop(both);

        return ok;
    }

    // freed
    //   how many elements free_deep has given back. It hands each element's
    // address over, and here each is a pointer to what it owns.
    int freed = 0;

    // count_free
    //   function: frees what the element points to, and counts it.
    void
    count_free(
        void* _element
    )
    {
        ++freed;
        std::free(*static_cast<void**>(_element));

        return;
    }
}

/*
tests_circular_array_mtx_parity_script
  Runs one ring of each kind through 200 random scripts.
  Tests the following:
  - the same status from every call, the same elements after it, and the same
    answers from every call that only reads
  - the lock free after every call
*/
static
bool
tests_circular_array_mtx_parity_script()
{
    for (unsigned seed = 1; seed <= 200u; ++seed)
    {
        D_TEST_REQUIRE(script(seed));
    }

    return true;
}

/*
tests_circular_array_mtx_parity_null
  A ring that isn't there.
  Tests the following:
  - NULL_ARGUMENT, a count of zero, or nothing at all, from every call
*/
static
bool
tests_circular_array_mtx_parity_null()
{
    constexpr int NONE  = D_CONTAINER_STATUS_NULL_ARGUMENT;
    int           value = 1;
    std::size_t   where = 0;
    void*         all   = D_NULLPTR;
    struct dj_circular_array_mtx* const no = D_NULLPTR;
    struct dj_circular_array_mtx*       out = D_NULLPTR;

    D_TEST_REQUIRE(d_container_code(d_circular_array_mtx_new(4u,
                                                             sizeof(int),
                                                             D_NULLPTR)) ==
                   NONE);
    D_TEST_REQUIRE(d_container_code(d_circular_array_mtx_new(0u,
                                                             sizeof(int),
                                                             &out)) ==
                   D_CONTAINER_STATUS_INVALID_ARGUMENT);
    D_TEST_REQUIRE(out == D_NULLPTR);
    D_TEST_REQUIRE(
        d_container_code(d_circular_array_mtx_new_copy(no,
                                                       &out)) == NONE);
    D_TEST_REQUIRE(
        d_container_code(d_circular_array_mtx_new_copy_resized(no,
                                                               4u,
                                                               &out)) ==
        NONE);
    D_TEST_REQUIRE(d_container_code(d_circular_array_mtx_get(no,
                                                             0,
                                                             &value)) == NONE);
    D_TEST_REQUIRE(d_container_code(d_circular_array_mtx_set(no,
                                                             0,
                                                             &value)) == NONE);
    D_TEST_REQUIRE(
        d_container_code(d_circular_array_mtx_front(no,
                                                    &value)) == NONE);
    D_TEST_REQUIRE(d_container_code(d_circular_array_mtx_back(no,
                                                              &value)) == NONE);
    D_TEST_REQUIRE(d_container_code(d_circular_array_mtx_peek(no,
                                                              &value)) == NONE);
    D_TEST_REQUIRE(
        d_container_code(d_circular_array_mtx_peek_back(no,
                                                        &value)) == NONE);
    D_TEST_REQUIRE(d_container_code(d_circular_array_mtx_push(no,
                                                              &value)) == NONE);
    D_TEST_REQUIRE(
        d_container_code(d_circular_array_mtx_push_front(no,
                                                         &value)) == NONE);
    D_TEST_REQUIRE(
        d_container_code(d_circular_array_mtx_push_back(no,
                                                        &value)) == NONE);
    D_TEST_REQUIRE(d_container_code(d_circular_array_mtx_push_all(no,
                                                                  &value,
                                                                  1u)) == NONE);
    D_TEST_REQUIRE(d_container_code(d_circular_array_mtx_push_all_front(no,
                                                                        &value,
                                                                        1u)) ==
                   NONE);
    D_TEST_REQUIRE(
        d_container_code(d_circular_array_mtx_push_overwrite(no,
                                                             &value)) == NONE);
    D_TEST_REQUIRE(
        d_container_code(d_circular_array_mtx_push_front_overwrite(no,
                                                                   &value)) ==
        NONE);
    D_TEST_REQUIRE(
        d_container_code(d_circular_array_mtx_push_all_overwrite(no,
                                                                 &value,
                                                                 1u)) ==
        NONE);
    D_TEST_REQUIRE(
        d_container_code(d_circular_array_mtx_pop_to(no,
                                                     &value)) == NONE);
    D_TEST_REQUIRE(
        d_container_code(d_circular_array_mtx_pop_front_to(no,
                                                           &value)) == NONE);
    D_TEST_REQUIRE(
        d_container_code(d_circular_array_mtx_pop_back_to(no,
                                                          &value)) == NONE);
    D_TEST_REQUIRE(d_container_code(d_circular_array_mtx_clear(no)) == NONE);
    D_TEST_REQUIRE(d_container_code(d_circular_array_mtx_fill(no,
                                                              &value)) == NONE);
    D_TEST_REQUIRE(
        d_container_code(d_circular_array_mtx_rotate_left(no,
                                                          1u)) == NONE);
    D_TEST_REQUIRE(
        d_container_code(d_circular_array_mtx_rotate_right(no,
                                                           1u)) == NONE);
    D_TEST_REQUIRE(d_container_code(d_circular_array_mtx_reverse(no)) == NONE);
    D_TEST_REQUIRE(d_container_code(d_circular_array_mtx_swap(no,
                                                              0,
                                                              1)) == NONE);
    D_TEST_REQUIRE(
        d_container_code(d_circular_array_mtx_linearize(no)) == NONE);
    D_TEST_REQUIRE(
        d_container_code(d_circular_array_mtx_to_linear_array(no,
                                                              &all)) == NONE);
    D_TEST_REQUIRE(d_container_code(d_circular_array_mtx_copy_to(no,
                                                                 &value,
                                                                 1u)) == NONE);
    D_TEST_REQUIRE(d_container_code(d_circular_array_mtx_find(no,
                                                              &value,
                                                              order,
                                                              &where)) ==
                   NONE);
    D_TEST_REQUIRE(d_container_code(d_circular_array_mtx_find_last(no,
                                                                   &value,
                                                                   order,
                                                                   &where)) ==
                   NONE);
    D_TEST_REQUIRE(d_circular_array_mtx_count_value(no,
                                                    &value,
                                                    order) == 0u);
    D_TEST_REQUIRE(d_circular_array_mtx_count(no) == 0u);
    D_TEST_REQUIRE(d_circular_array_mtx_capacity(no) == 0u);
    D_TEST_REQUIRE(d_circular_array_mtx_available_space(no) == 0u);
    D_TEST_REQUIRE(d_circular_array_mtx_element_size(no) == 0u);

    seen.clear();
    d_circular_array_mtx_foreach(no,
                                 see);
    d_circular_array_mtx_foreach_reverse(no,
                                         see);
    d_circular_array_mtx_sort(no,
                              order);
    d_circular_array_mtx_free(no);
    d_circular_array_mtx_free_deep(no,
                                   count_free);
    D_TEST_REQUIRE(seen.empty());

    // the rest of the ways to make one
    D_TEST_REQUIRE(
        d_container_code(d_circular_array_mtx_new_from_args(4u,
                                                            sizeof(int),
                                                            2u,
                                                            &out,
                                                            1,
                                                            2)) == OK);
    D_TEST_REQUIRE(d_circular_array_mtx_count(out) == 2u);
    D_TEST_REQUIRE(d_container_code(d_circular_array_mtx_get(out,
                                                             -1,
                                                             &value)) == OK);
    D_TEST_REQUIRE(value == 2);
    d_circular_array_mtx_free(out);

    // an element narrower than an int comes through `...` as one
    short narrow = 0;

    D_TEST_REQUIRE(
        d_container_code(d_circular_array_mtx_new_from_args(4u,
                                                            sizeof(short),
                                                            2u,
                                                            &out,
                                                            0x1234,
                                                            -2)) == OK);
    D_TEST_REQUIRE(d_container_code(d_circular_array_mtx_get(out,
                                                             0,
                                                             &narrow)) == OK);
    D_TEST_REQUIRE(narrow == 0x1234);
    D_TEST_REQUIRE(d_container_code(d_circular_array_mtx_get(out,
                                                             1,
                                                             &narrow)) == OK);
    D_TEST_REQUIRE(narrow == -2);
    d_circular_array_mtx_free(out);

    D_TEST_REQUIRE(d_container_code(
                       d_circular_array_mtx_new_default_capacity(sizeof(void*),
                                                                 &out)) == OK);

    for (int i = 0; i < 3; ++i)
    {
        void* block = std::malloc(4u);

        D_TEST_REQUIRE(
            d_container_code(d_circular_array_mtx_push(out,
                                                       &block)) == OK);
    }

    freed = 0;
    d_circular_array_mtx_free_deep(out,
                                   count_free);
    D_TEST_REQUIRE(freed == 3);

    return true;
}

/*
tests_circular_array_mtx_parity_threads
  Three threads put 4,000 numbers each into a ring of eight, two take them out,
and one reads it meanwhile.
  Tests the following:
  - every number out once
  - each thread's numbers in the order it put them in, to whoever took them
  - never more in the ring than it has room for
*/
static
bool
tests_circular_array_mtx_parity_threads()
{
    constexpr int                 EACH   = 4000;
    constexpr int                 GIVERS = 3;
    struct dj_circular_array_mtx* ring   = D_NULLPTR;
    std::atomic<int>              left(EACH * GIVERS);
    std::atomic<bool>             sound(true);
    std::vector<int>              taken[2];
    std::vector<std::thread>      threads;

    D_TEST_REQUIRE(d_container_code(d_circular_array_mtx_new(8u,
                                                             sizeof(int),
                                                             &ring)) == OK);

    for (int giver = 0; giver < GIVERS; ++giver)
    {
        threads.emplace_back(
            [ring, giver]()
            {
                for (int i = 0; i < EACH; ++i)
                {
                    const int number = (giver * EACH) + i;

                    while (d_container_code(
                               d_circular_array_mtx_push_back(ring,
                                                              &number)) != OK)
                    {
                        std::this_thread::yield();
                    }
                }
            });
    }

    for (std::vector<int>& mine : taken)
    {
        threads.emplace_back(
            [ring, &left, &mine]()
            {
                int number = 0;

                while (left.load() > 0)
                {
                    if (d_container_code(
                            d_circular_array_mtx_pop_front_to(ring,
                                                              &number)) == OK)
                    {
                        mine.push_back(number);
                        --left;
                    }
                    else
                    {
                        std::this_thread::yield();
                    }
                }
            });
    }

    threads.emplace_back(
        [ring, &left, &sound]()
        {
            while (left.load() > 0)
            {
                int all[8];

                // both calls look at a whole ring: it is held for each
                if ( (d_circular_array_mtx_count(ring) > 8u) ||
                     (d_container_code(
                          d_circular_array_mtx_copy_to(ring,
                                                       all,
                                                       8u)) != OK) )
                {
                    sound = false;
                }

                std::this_thread::yield();
            }
        });

    for (std::thread& thread : threads)
    {
        thread.join();
    }

    std::vector<int> times(static_cast<std::size_t>(EACH * GIVERS),
                           0);

    for (const std::vector<int>& mine : taken)
    {
        int last[GIVERS] = { -1, -1, -1 };

        for (int number : mine)
        {
            const int giver = number / EACH;

            ++times[static_cast<std::size_t>(number)];
            D_TEST_REQUIRE(number > last[giver]);
            last[giver] = number;
        }
    }

    for (int count : times)
    {
        D_TEST_REQUIRE(count == 1);
    }

    D_TEST_REQUIRE(sound.load());
    D_TEST_REQUIRE(d_container_code(d_circular_array_mtx_is_empty(ring)) == OK);
    d_circular_array_mtx_free(ring);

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
        D_TEST_CASE(tests_circular_array_mtx_parity_script,
                    "random scripts, with the lock and without"),
        D_TEST_CASE(tests_circular_array_mtx_parity_null,
                    "a ring that isn't there, and the ways to make one"),
        D_TEST_CASE(tests_circular_array_mtx_parity_threads,
                    "numbers put in and taken out by threads")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "circular_array_mtx",
          "a dj_circular_array_mtx and a dj_circular_array, step by step",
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
        "circular_array_mtx",
        "the ring that holds a mutex against the ring that doesn't",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "circular_array_mtx parity",
                              modules,
                              1);
}
