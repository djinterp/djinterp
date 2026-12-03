/*******************************************************************************
* djinterp [c][test]                             test_suite_machine_tests_djin.c
*
* The test_suite_machine suite, block "djin": test_suite.h's option_env
* schema and d_test_suite_options_from_env, on a frame over storage of the
* test's own.
*
*
* path:      /tests/djinterp/modules/test/c/test_suite_machine_tests_djin.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.02
*******************************************************************************/
#include "./test_suite_machine_tests.h"  // corresponding header

// std
#include <stdio.h>   // stderr, stdout
#include <string.h>  // strcmp


#if ( D_INTERNAL_TEST_SUITE_MACHINE && RE_STD_HAS_INT64 )
    // dj_tests_test_suite_machine_storage
    //   struct: room for one frame that declares the schema and binds each
    // of its variables a few times over.
    D_OPTION_ENV_DECLARE(dj_tests_test_suite_machine_storage,
                         32,
                         D_TEST_SUITE_ENV_VAR_COUNT,
                         512);

    /**
     * @brief Sets up a frame over `_storage`, declaring the schema when
     *        `_is_declared`.
     *
     * @param[out] _env          the frame.
     * @param[out] _storage      its storage.
     * @param[in]  _is_declared  whether the frame declares the schema.
     * @return `true` when the frame was made, and declared if asked.
     */
    static bool
    d_tests_test_suite_machine_frame(
        struct dj_option_env*                       _env,
        struct dj_tests_test_suite_machine_storage* _storage,
        bool                                        _is_declared
    )
    {
        const struct dj_tests_test_suite_machine_storage empty =
            D_OPTION_ENV_STORAGE_INIT;

        *_storage = empty;

        // the frame, then the schema if asked
        if (!D_OPTION_ENV_VIEW(_env,
                               *_storage).is_ok)
        {
            return false;
        }

        return ( (!_is_declared) ||
                 (d_option_env_declare_all(_env,
                                           d_test_suite_env_vars(),
                                           D_TEST_SUITE_ENV_VAR_COUNT)
                      .is_ok) );
    }

    /**
     * @brief Whether two sets of options read the same.
     *
     * @param[in] _a  one.
     * @param[in] _b  the other.
     * @return `true` when every member matches.
     */
    static bool
    d_tests_test_suite_machine_same(
        const struct dj_test_suite_options* _a,
        const struct dj_test_suite_options* _b
    )
    {
        return ( (_a->show == _b->show)                       &&
                 (_a->table == _b->table)                     &&
                 (_a->color == _b->color)                     &&
                 (_a->stream == _b->stream)                   &&
                 (_a->filter == _b->filter)                   &&
                 (_a->ostream == _b->ostream)                 &&
                 (_a->output == _b->output)                   &&
                 (_a->timing == _b->timing)                   &&
                 (_a->time_unit == _b->time_unit)             &&
                 (_a->stop_on_failure == _b->stop_on_failure) &&
                 (_a->max_failures == _b->max_failures)       &&
                 (_a->repeat == _b->repeat)                   &&
                 (_a->repeat_until == _b->repeat_until)       &&
                 (_a->update == _b->update) );
    }

    /*
    d_tests_test_suite_machine_schema
      The schema.
      Tests the following:
      - twelve rows, in the documented order
      - each knob row's default is its knob's value, and names the knob
      - the ranges and the choices' names are the command line's
      - a frame declares the schema once; a second declaration is refused
    */
    bool
    d_tests_test_suite_machine_schema(void)
    {
        static const char* const names[D_TEST_SUITE_ENV_VAR_COUNT] =
        {
            "test_show",           "test_table",        "test_color",
            "test_timing",         "test_time_unit",    "test_stop_on_failure",
            "test_max_failures",   "test_repeat",       "test_repeat_until",
            "test_update",         "test_filter",       "test_output"
        };

        const struct dj_option_env_var*            vars    =
            d_test_suite_env_vars();
        struct dj_tests_test_suite_machine_storage storage;
        struct dj_option_env                       env;

        D_TEST_REQUIRE(vars != NULL);
        D_TEST_REQUIRE(D_TEST_SUITE_ENV_VAR_COUNT == 12u);

        // each row's name, in order
        for (uint32_t i = 0; i < D_TEST_SUITE_ENV_VAR_COUNT; ++i)
        {
            D_TEST_REQUIRE(strcmp(vars[i].name,
                                  names[i]) == 0);
        }

        D_TEST_REQUIRE(vars[0].integer == (int64_t)D_INTERNAL_TEST_SUITE_SHOW);
        D_TEST_REQUIRE(vars[0].name_count == 3u);
        D_TEST_REQUIRE(vars[2].name_count == 3u);
        D_TEST_REQUIRE(vars[4].name_count == 5u);
        D_TEST_REQUIRE(vars[4].integer ==
                       (int64_t)D_INTERNAL_TEST_SUITE_TIME_UNIT);
        D_TEST_REQUIRE( (vars[6].minimum == 0) &&
                        (vars[6].maximum == 2147483647) );
        D_TEST_REQUIRE( (vars[7].minimum == 1) &&
                        (vars[7].maximum == 1000000) );
        D_TEST_REQUIRE(vars[7].integer ==
                       (int64_t)D_INTERNAL_TEST_SUITE_REPEAT);
        D_TEST_REQUIRE(vars[8].name_count == 2u);

        // each knob row names its knob
        for (uint32_t i = 0; i < 10u; ++i)
        {
            D_TEST_REQUIRE(vars[i].knob != NULL);
        }

        D_TEST_REQUIRE(d_tests_test_suite_machine_frame(&env,
                                                        &storage,
                                                        true));
        D_TEST_REQUIRE(!d_option_env_declare_all(&env,
                                                 vars,
                                                 D_TEST_SUITE_ENV_VAR_COUNT)
                            .is_ok);

        return true;
    }

    /*
    d_tests_test_suite_machine_defaults
      Reading a frame that changes nothing.
      Tests the following:
      - a frame that declares the schema and binds nothing reads the knobs
      - so does a frame that does not declare it, and no frame at all
      - the options read need somewhere to go
    */
    bool
    d_tests_test_suite_machine_defaults(void)
    {
        struct dj_tests_test_suite_machine_storage storage;
        struct dj_option_env                       env;
        struct dj_test_suite_options               knobs = {0};
        struct dj_test_suite_options               read  = {0};

        d_test_suite_options_init(&knobs);

        D_TEST_REQUIRE(d_tests_test_suite_machine_frame(&env,
                                                        &storage,
                                                        true));
        D_TEST_REQUIRE(d_test_suite_options_from_env(&env,
                                                     D_OPTION_ENV_GLOBAL,
                                                     &read));
        D_TEST_REQUIRE(d_tests_test_suite_machine_same(&read,
                                                       &knobs));

        D_TEST_REQUIRE(d_tests_test_suite_machine_frame(&env,
                                                        &storage,
                                                        false));
        D_TEST_REQUIRE(d_test_suite_options_from_env(&env,
                                                     D_OPTION_ENV_GLOBAL,
                                                     &read));
        D_TEST_REQUIRE(d_tests_test_suite_machine_same(&read,
                                                       &knobs));

        D_TEST_REQUIRE(d_test_suite_options_from_env(NULL,
                                                     D_OPTION_ENV_GLOBAL,
                                                     &read));
        D_TEST_REQUIRE(d_tests_test_suite_machine_same(&read,
                                                       &knobs));
        D_TEST_REQUIRE(!d_test_suite_options_from_env(&env,
                                                      D_OPTION_ENV_GLOBAL,
                                                      NULL));

        return true;
    }

    /*
    d_tests_test_suite_machine_bound
      Bindings made by text.
      Tests the following:
      - each variable bound becomes its option, by name for the choices
      - test_filter is borrowed from the frame; test_output reads as
        --output does: stderr is the stream, a path the output
    */
    bool
    d_tests_test_suite_machine_bound(void)
    {
        static const char* const lines[] =
        {
            "test_show=checks",          "test_table=false",
            "test_color=never",          "test_timing=true",
            "test_time_unit=us",         "test_stop_on_failure=true",
            "test_max_failures=4",       "test_repeat=9",
            "test_repeat_until=failure", "test_update=true",
            "test_filter=text",          "test_output=stderr"
        };

        struct dj_tests_test_suite_machine_storage storage;
        struct dj_option_env                       env;
        struct dj_test_suite_options               read = {0};

        D_TEST_REQUIRE(d_tests_test_suite_machine_frame(&env,
                                                        &storage,
                                                        true));

        // each binding, by text
        for (size_t i = 0; i < sizeof(lines) / sizeof(lines[0]); ++i)
        {
            D_TEST_REQUIRE(d_option_env_put(&env,
                                            lines[i]).is_ok);
        }

        D_TEST_REQUIRE(d_test_suite_options_from_env(&env,
                                                     D_OPTION_ENV_GLOBAL,
                                                     &read));
        D_TEST_REQUIRE(read.show == D_TEST_SUITE_SHOW_CHECKS);
        D_TEST_REQUIRE(!read.table);
        D_TEST_REQUIRE(read.color == D_TEST_SUITE_COLOR_NEVER);
        D_TEST_REQUIRE(read.timing);
        D_TEST_REQUIRE(read.time_unit == D_TEST_SUITE_TIME_US);
        D_TEST_REQUIRE(read.stop_on_failure);
        D_TEST_REQUIRE(read.max_failures == 4);
        D_TEST_REQUIRE(read.repeat == 9);
        D_TEST_REQUIRE(read.repeat_until == D_TEST_SUITE_REPEAT_UNTIL_FAILURE);
        D_TEST_REQUIRE(read.update);
        D_TEST_REQUIRE( (read.filter) &&
                        (strcmp(read.filter,
                                "text") == 0) );
        D_TEST_REQUIRE( (read.stream == stderr) &&
                        (read.output == NULL) );

        D_TEST_REQUIRE(d_option_env_put(&env,
                                        "test_output=report.txt").is_ok);
        D_TEST_REQUIRE(d_test_suite_options_from_env(&env,
                                                     D_OPTION_ENV_GLOBAL,
                                                     &read));
        D_TEST_REQUIRE( (read.output) &&
                        (strcmp(read.output,
                                "report.txt") == 0) );

        return true;
    }

    /*
    d_tests_test_suite_machine_refused
      What the schema keeps out.
      Tests the following:
      - a repeat of 0 or above a million, and a negative max_failures, are
        refused when bound
      - a choice that names none of its values is refused
      - what was refused leaves the knob's value in force
    */
    bool
    d_tests_test_suite_machine_refused(void)
    {
        static const char* const refused[] =
        {
            "test_repeat=0",          "test_repeat=1000001",
            "test_max_failures=-1",   "test_color=blue",
            "test_time_unit=hours",   "test_repeat_until=never",
            "test_show=everything"
        };

        struct dj_tests_test_suite_machine_storage storage;
        struct dj_option_env                       env;
        struct dj_test_suite_options               knobs = {0};
        struct dj_test_suite_options               read  = {0};

        d_test_suite_options_init(&knobs);

        D_TEST_REQUIRE(d_tests_test_suite_machine_frame(&env,
                                                        &storage,
                                                        true));

        // each binding refused
        for (size_t i = 0; i < sizeof(refused) / sizeof(refused[0]); ++i)
        {
            D_TEST_REQUIRE(!d_option_env_put(&env,
                                             refused[i]).is_ok);
        }

        D_TEST_REQUIRE(d_test_suite_options_from_env(&env,
                                                     D_OPTION_ENV_GLOBAL,
                                                     &read));
        D_TEST_REQUIRE(d_tests_test_suite_machine_same(&read,
                                                       &knobs));

        return true;
    }
#else
    // the djin is not built: each test says so, and skips
    bool
    d_tests_test_suite_machine_schema(void)
    {
        D_TEST_SKIP("built without D_CFG_TEST_MACHINE");

        return true;
    }

    bool
    d_tests_test_suite_machine_defaults(void)
    {
        D_TEST_SKIP("built without D_CFG_TEST_MACHINE");

        return true;
    }

    bool
    d_tests_test_suite_machine_bound(void)
    {
        D_TEST_SKIP("built without D_CFG_TEST_MACHINE");

        return true;
    }

    bool
    d_tests_test_suite_machine_refused(void)
    {
        D_TEST_SKIP("built without D_CFG_TEST_MACHINE");

        return true;
    }
#endif  // D_INTERNAL_TEST_SUITE_MACHINE && RE_STD_HAS_INT64
