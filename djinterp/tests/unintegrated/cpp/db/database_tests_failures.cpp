/*******************************************************************************
* djinterp [db]                                      database_tests_failures.cpp
*
*   Tests for how core/db reports what fails (db_failure.hpp): the failure
* value, DFailure, the DResult that carries it or a value, the helpers that
* make one, the guard for a broken precondition, and the refusals of text a
* NUL would cut short (database.hpp 1).
*
*
* requires:  C++20
* path:      /tests/unintegrated/cpp/db/database_tests_failures.cpp
* link(s):   TBA
* author(s): TBA                                                    created: TBA
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <stdexcept>  // std::out_of_range, std::logic_error,
                      // std::invalid_argument
#include <string>     // std::string
// djinterp
#include "database_tests.hpp"  // the suite's checks and declarations


NS_DJINTERP
NS_DB
namespace testing
{
    /*
    tests_failure_kinds
      Verifies the four kinds of failure are distinct.
      Tests the following:
      - connection, query, transaction and conversion differ pairwise
    */
    bool tests_failure_kinds()
    {
        const DFailureKind kinds[] = { DFailureKind::connection,
                                       DFailureKind::query,
                                       DFailureKind::transaction,
                                       DFailureKind::conversion };

        // each against every later one
        for (std::size_t i = 0u; i < 4u; ++i)
        {
            for (std::size_t j = i + 1u; j < 4u; ++j)
            {
                D_DB_CHECK(kinds[i] != kinds[j]);
            }
        }

        return true;
    }

    /*
    tests_failure_fields
      Verifies a failure keeps what it was made with.
      Tests the following:
      - the kind, the code and the message, as given
      - internal::fail makes the failure an expected is made from
    */
    bool tests_failure_fields()
    {
        const DFailure failure{ DFailureKind::query, 42, "q" };

        D_DB_CHECK(failure.m_kind == DFailureKind::query);
        D_DB_CHECK(failure.m_code == 42);
        D_DB_CHECK(failure.m_message == "q");

        const DResult<int> made = internal::fail(DFailureKind::connection,
                                                 D_DB_INVALID_ARGUMENT,
                                                 "connect: refused");

        D_DB_CHECK(!made.has_value());
        D_DB_CHECK(made.error().m_kind == DFailureKind::connection);
        D_DB_CHECK(made.error().m_code == D_DB_INVALID_ARGUMENT);
        D_DB_CHECK(made.error().m_message == "connect: refused");

        const DResult<void> passed = internal::fail(failure);

        D_DB_CHECK( (!passed.has_value()) &&
                    (passed.error() == failure) );

        return true;
    }

    /*
    tests_failure_equality
      Verifies two failures compare by their kinds, codes and messages.
      Tests the following:
      - equal where all three are
      - unequal where any one differs
    */
    bool tests_failure_equality()
    {
        const DFailure failure{ DFailureKind::transaction, 7, "commit" };

        D_DB_CHECK(failure == (DFailure{ DFailureKind::transaction, 7,
                                         "commit" }));
        D_DB_CHECK(failure != (DFailure{ DFailureKind::query, 7, "commit" }));
        D_DB_CHECK(failure != (DFailure{ DFailureKind::transaction, 8,
                                         "commit" }));
        D_DB_CHECK(failure != (DFailure{ DFailureKind::transaction, 7,
                                         "rollback" }));

        return true;
    }

    /*
    tests_result_value
      Verifies a DResult that holds a value.
      Tests the following:
      - it holds the value, and has no failure
      - it compares to a value as std::expected does: equal to its value,
        unequal to another; a failure equals no value
      - two results compare by their values, or by their failures
    */
    bool tests_result_value()
    {
        const DResult<int> held(5);
        const DResult<int> failed = internal::fail(DFailureKind::query,
                                                   1,
                                                   "x");

        D_DB_CHECK( (held.has_value()) &&
                    (*held == 5) );
        D_DB_CHECK( (held == 5) &&
                    (held != 6) );
        D_DB_CHECK( (failed != 5) &&
                    (failed != 1) );
        D_DB_CHECK(held == DResult<int>(5));
        D_DB_CHECK(held != failed);
        D_DB_CHECK(failed == DResult<int>(internal::fail(DFailureKind::query,
                                                         1,
                                                         "x")));

        const DResult<void> done;

        D_DB_CHECK(done.has_value());

        return true;
    }

    /*
    tests_broken_precondition
      Verifies the guard for a precondition a caller broke.
      Tests the following:
      - where exceptions are on, it throws the standard exception each kind
        names, with the words given
    */
    bool tests_broken_precondition()
    {
#if (D_ENV_CPP98_HAS_EXCEPTION == 1)
        bool past     = false;
        bool order    = false;
        bool argument = false;

        try
        {
            internal::broken_precondition(DPrecondition::out_of_range,
                                          "get: past");
        }
        catch (const std::out_of_range& _e)
        {
            past = (std::string(_e.what()) == "get: past");
        }

        try
        {
            internal::broken_precondition(DPrecondition::logic_error,
                                          "start: twice");
        }
        catch (const std::logic_error& _e)
        {
            order = (std::string(_e.what()) == "start: twice");
        }

        try
        {
            internal::broken_precondition(DPrecondition::invalid_argument,
                                          "key: short");
        }
        catch (const std::invalid_argument& _e)
        {
            argument = (std::string(_e.what()) == "key: short");
        }

        D_DB_CHECK(past);
        D_DB_CHECK(order);
        D_DB_CHECK(argument);
#endif  // D_ENV_CPP98_HAS_EXCEPTION

        return true;
    }

    /*
    tests_refuse_nul
      Verifies the refusals of text a NUL would cut short.
      Tests the following:
      - refuse_nul fails with a query failure, D_DB_INVALID_ARGUMENT, naming
        the operation and what was refused
      - refuse_nul_setting fails likewise, with a connection failure
      - text without a NUL passes both
    */
    bool tests_refuse_nul()
    {
        const DResult<void> text =
            internal::refuse_nul(std::string("x\0", 2), "execute", "the SQL");
        const DResult<void> setting =
            internal::refuse_nul_setting(std::string("\0", 1), "op", "host");

        D_DB_CHECK( (!text.has_value())                             &&
                    (text.error().m_kind == DFailureKind::query)    &&
                    (text.error().m_code == D_DB_INVALID_ARGUMENT)  &&
                    (text.error().m_message ==
                     "execute: the SQL holds a NUL character") );
        D_DB_CHECK( (!setting.has_value())                                &&
                    (setting.error().m_kind == DFailureKind::connection)  &&
                    (setting.error().m_code == D_DB_INVALID_ARGUMENT) );
        D_DB_CHECK(internal::refuse_nul("plain", "op").has_value());
        D_DB_CHECK(
            internal::refuse_nul_setting("plain", "op", "host").has_value());

        return true;
    }

}   // namespace testing
NS_END  // db
NS_END  // djinterp


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
