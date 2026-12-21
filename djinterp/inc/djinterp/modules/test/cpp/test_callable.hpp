/*******************************************************************************
* djinterp [test]                                              test_callable.hpp
*
* DTestCallableTable, the store of deferred test work.
*   test_common.hpp and test_object.hpp name the table but do not define it. A
* DTestObject stays a flat, trivially copyable, constexpr-friendly value
* because its run-time work is not held in it: the node carries only a
* DTestCallableId, and the closure lives here, in a table the handler (or
* test_builder.hpp's builder) binds and calls during the walk.
*
*   A test is a thunk. What is stored is a deferred boolean computation, a
* `std::function<bool()>`. A leaf passes or fails by the value its thunk
* gives, and a richer leaf is built by composing thunks with boolean algebra
* (a short-circuit and for joined assertions, an or for alternatives). The
* node stays data; the behavior is a value in this table.
*
*   Ids from 1. 0 (k_no_callable, from test_common.hpp) means no deferred work
* and is never handed out: a node with it is fully evaluated by the data in
* its m_result and m_status. add() gives the next free id; the table only
* grows by appending, so an id, once given, holds for the table's life.
*
*   Composition. compose_and and compose_or fold a clause into the thunk
* already bound to an id, short-circuiting as their names say. They are the
* table's spelling of functional/predicate.hpp's combinators (predicate_and
* or all_of, predicate_or or any_of); the table erases the clauses' types to
* thunk_type so leaves of mixed assertion shapes share one row type.
*
*   Run time only. std::function is a run-time facility, so binding and
* calling are not constant expressions. It matches the framework's split: a
* DTestObject's evaluation may be constexpr (D_TEST_CONSTEXPR), but calling
* deferred work, like dispatching events, happens at run time.
*
*   C++11 or later; below it this header is empty.
*
* HOW TO USE
* ----------
*     DTestCallableTable table;
*     DTestCallableId    id = table.add([]{ return 1 + 1 == 2; });
*
*     table.invoke(id);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/test_callable.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.17
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE CALLABLE TABLE
    ------------------
    1.  DTestCallableTable
*/

#ifndef DJINTERP_TEST_CALLABLE_HPP
#define DJINTERP_TEST_CALLABLE_HPP 1

// the floor: below C++11 this file is empty
#include "../../../env/env.h"  // D_ENV_LANG_IS_CPP11_OR_HIGHER
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>     // std::size_t
#include <functional>  // std::function
#include <vector>      // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "./test_common.hpp"          // DTestCallableId


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  THE CALLABLE TABLE
//==============================================================================

// 1.1    DTestCallableTable
//------------------------------------------------------------------------------
// DTestCallableTable
//   class: the store of deferred test work. It maps each DTestCallableId it
// gives to a `std::function<bool()>` thunk, which its owner may call or
// compose further. A DTestObject names a row by its id alone, so it stays
// flat and trivially copyable while its run-time work lives here.
//
//   0 (k_no_callable) is never stored or given; rows are kept from 1, so id
// `n` is at index `n - 1`.
//
//     DTestCallableTable table;
//     DTestCallableId    id = table.add([]{ return 1 + 1 == 2; });
//
//     table.compose_and(id,
//                       []{ return true; });
//
//     const bool ok = table.invoke(id);
class DTestCallableTable
{
public:
    // thunk_type
    //   type: one deferred boolean computation: the value a test leaf comes
    // to when it runs.
    using thunk_type = std::function<bool()>;
    using size_type  = std::size_t;

    // 1.1.1
    // Construction

    /**
     * @brief Makes an empty table; the first add() gives id 1.
     */
    DTestCallableTable()
        : m_thunks()
    {}

    // 1.1.2
    // Binding

    /**
     * @brief Stores `_thunk` in a new row.
     *
     * @warning Allocates.
     *
     * @param[in] _thunk  the work; moved in.
     * @return the row's id, from 1; it holds for the table's life.
     */
    DTestCallableId add(
        thunk_type _thunk
    )
    {
        m_thunks.push_back(static_cast<thunk_type&&>(_thunk));

        // ids are from 1, so the id is the new size, not size - 1
        return static_cast<DTestCallableId>(m_thunks.size());
    }

    // 1.1.3
    // Composition

    /**
     * @brief Joins `_clause` to the thunk bound to `_id` with a short-circuit
     *        and: the row then passes when both pass.
     *
     * @param[in] _id      the row.
     * @param[in] _clause  the clause; moved in.
     * @post An unbound row inside the table takes `_clause` alone; an id past
     *       the table changes nothing.
     */
    void compose_and(
        DTestCallableId _id,
        thunk_type      _clause
    )
    {
        m_compose_with(_id,
                       static_cast<thunk_type&&>(_clause),
                       true);

        return;
    }

    /**
     * @brief Joins `_clause` to the thunk bound to `_id` with a short-circuit
     *        or: the row then passes when either passes.
     *
     * @param[in] _id      the row.
     * @param[in] _clause  the clause; moved in.
     * @post An unbound row inside the table takes `_clause` alone; an id past
     *       the table changes nothing.
     */
    void compose_or(
        DTestCallableId _id,
        thunk_type      _clause
    )
    {
        m_compose_with(_id,
                       static_cast<thunk_type&&>(_clause),
                       false);

        return;
    }

    /**
     * @brief Replaces the thunk bound to `_id` with what `_mapper` makes of
     *        it.
     *
     * @param[in] _id      the row.
     * @param[in] _mapper  takes the row's thunk and gives its replacement.
     * @post An unbound row is left alone.
     *
     * The mapper lets a caller wrap one row (fold a side effect onto failure,
     * say, or remember a result) without touching any other.
     */
    void transform(
        DTestCallableId                       _id,
        std::function<thunk_type(thunk_type)> _mapper
    )
    {
        // nothing is bound to map
        if (!has(_id))
        {
            return;
        }

        m_thunks[m_index_of(_id)] = _mapper(m_thunks[m_index_of(_id)]);

        return;
    }

    // 1.1.4
    // Queries and calls

    /**
     * @brief Says whether `_id` names a row with a callable thunk.
     *
     * @param[in] _id  the id.
     * @return `true` when it is not 0, is inside the table, and its row is
     *         bound.
     */
    bool has(
        DTestCallableId _id
    ) const D_NOEXCEPT
    {
        return ( (_id != k_no_callable)               &&
                 (m_index_of(_id) < m_thunks.size())  &&
                 (static_cast<bool>(m_thunks[m_index_of(_id)])) );
    }

    /**
     * @brief Runs the thunk bound to `_id`.
     *
     * @param[in] _id  the row.
     * @return the thunk's result; `false` when the row is unbound, so an
     *         absent row reads as a leaf that did not pass instead of
     *         throwing.
     */
    bool invoke(
        DTestCallableId _id
    ) const
    {
        // an absent row does not pass
        if (!has(_id))
        {
            return false;
        }

        return m_thunks[m_index_of(_id)]();
    }

    /**
     * @brief Gives how many rows have been given: the highest live id.
     *
     * @return the count.
     */
    size_type size() const D_NOEXCEPT
    {
        return m_thunks.size();
    }

    /**
     * @brief Says whether no row has been given.
     *
     * @return `true` when the table is empty.
     */
    bool empty() const D_NOEXCEPT
    {
        return m_thunks.empty();
    }

    /**
     * @brief Drops every row.
     *
     * @post Ids given before the clear must not be used again.
     */
    void clear()
    {
        m_thunks.clear();

        return;
    }

private:
    // 1.1.5
    // Ids and indices

    /**
     * @brief Gives the index of the row with id `_id`.
     *
     * @param[in] _id  the id.
     * @pre `_id` is not 0; callers check with has().
     * @return `_id - 1`.
     */
    static
    size_type m_index_of(
        DTestCallableId _id
    ) D_NOEXCEPT
    {
        return (static_cast<size_type>(_id) - 1);
    }

    // 1.1.6
    // Composing

    /**
     * @brief Folds `_clause` into the row at `_id`: with a short-circuit and
     *        when `_conjoin` is `true`, and an or otherwise.
     *
     * @param[in] _id       the row.
     * @param[in] _clause   the clause; moved in.
     * @param[in] _conjoin  `true` for and, `false` for or.
     * @post An unbound row inside the table takes `_clause` alone; an id past
     *       the table, or 0, changes nothing.
     */
    void m_compose_with(
        DTestCallableId _id,
        thunk_type      _clause,
        bool            _conjoin
    )
    {
        // an unbound id cannot be folded into: bind the clause alone
        if (!has(_id))
        {
            // only inside the table
            if ( (_id != k_no_callable) &&
                 (m_index_of(_id) < m_thunks.size()) )
            {
                m_thunks[m_index_of(_id)] = static_cast<thunk_type&&>(_clause);
            }

            return;
        }

        thunk_type existing = m_thunks[m_index_of(_id)];

        // and, or or
        if (_conjoin)
        {
            m_thunks[m_index_of(_id)] =
                [existing, _clause]() -> bool
                {
                    return ( existing() &&
                             _clause() );
                };
        }
        else
        {
            m_thunks[m_index_of(_id)] =
                [existing, _clause]() -> bool
                {
                    return ( existing() ||
                             _clause() );
                };
        }

        return;
    }

    std::vector<thunk_type> m_thunks;  // the rows; id n at index n - 1
};

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TEST_CALLABLE_HPP
