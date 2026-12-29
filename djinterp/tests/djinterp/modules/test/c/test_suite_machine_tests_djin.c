/*******************************************************************************
* djinterp [test]                                test_suite_machine_tests_djin.c
*
* The test_suite_machine suite, block "djin": test_suite.h's option_env
* schema and d_test_suite_options_from_env, on a frame over storage of the
* test's own; and the djin `test` itself, registered with a registry of the
* test's own.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_machine_tests_djin.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "./test_suite_machine_tests.h"  // corresponding header

// std
#include <stdio.h>   // stderr, stdout
#include <string.h>  // memcpy, strcmp, strlen
// djinterp
#include "../../../../../inc/djinterp/modules/test/c/util/counter/test_counter.h"  // tally

#if ( D_INTERNAL_TEST_SUITE_MACHINE && RE_STD_HAS_INT64 )
    // dj_tests_test_suite_machine_storage
    //   struct: room for one frame that declares the schema and binds each
    // of its variables a few times over.
    D_OPTION_ENV_DECLARE(dj_tests_test_suite_machine_storage,
                         128,
                         D_TEST_SUITE_ENV_VAR_COUNT,
                         512);

    /**
     * @brief A result's status, from the result itself.
     *
     * @param[in] _result  the result.
     * @return its status; D_OPTION_STATUS_OK for a success.
     */
    static int32_t
    d_internal_tests_test_suite_machine_status(
        struct dj_option_result _result
    )
    {
        return d_option_result_status(&_result);
    }

    // dj_internal_tests_test_suite_machine_names
    //   constant: the schema's rows, in order.
    static const char* const
    dj_internal_tests_test_suite_machine_names[D_TEST_SUITE_ENV_VAR_COUNT] =
    {
        "show",         "table",           "filter",       "output",
        "color",        "timing",          "time_unit",    "stop_on_failure",
        "max_failures", "repeat",          "repeat_until", "update",
        "timeout_ms",   "timeout_mode",    "listeners",    "hook_failure",
        "paused_tests", "array_diffs",     "break_on",     "keep_temp",
        "leak_check",   "list",            "shuffle",      "seed",
        "report_junit", "report_tap",      "report_json",  "state",
        "rerun_failed", "failed_first",    "value_width",  "xpass_fails",
        "each",         "snapshot",        "snapshot_path",
        "snapshot_redact", "retries",      "flaky_fails",  "quarantine",
        "assume",       "deny",            "unknown_probe_fails",
        "list_probes",  "jobs",            "jobs_mode",    "jobs_report",
        "jobs_order",   "progress",        "durations",    "focus_fails",
        "watch",        "watch_paths",     "watch_run",    "watch_interval",
        "shard",        "shard_by",        "shard_env",    "list_format",
        "type_names",   "clock_step",      "clock_rate",   "clock_scope",
        "child",        "mock_calls",      "transcript_shell"
    };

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
    d_internal_tests_test_suite_machine_frame(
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
     * @brief Whether two texts are the same, NULL only the same as NULL.
     *
     * @param[in] _a  one; may be NULL.
     * @param[in] _b  the other; may be NULL.
     * @return `true` when both are NULL or both hold the same text.
     */
    static bool
    d_internal_tests_test_suite_machine_text_eq(
        const char* _a,
        const char* _b
    )
    {
        return ( (_a == _b) ||
                 ( (_a)  &&
                   (_b)  &&
                   (strcmp(_a,
                           _b) == 0) ) );
    }

    /**
     * @brief Whether two sets of options read the same.
     *
     * @param[in] _a  one.
     * @param[in] _b  the other.
     * @return `true` when every member matches.
     */
    static bool
    d_internal_tests_test_suite_machine_same(
        const struct dj_test_suite_options* _a,
        const struct dj_test_suite_options* _b
    )
    {
        return ( (_a->show == _b->show)                            &&
                 (_a->table == _b->table)                          &&
                 (_a->color == _b->color)                          &&
                 (_a->stream == _b->stream)                        &&
                 (_a->filter == _b->filter)                        &&
                 (_a->ostream == _b->ostream)                      &&
                 (_a->output == _b->output)                        &&
                 (_a->timing == _b->timing)                        &&
                 (_a->time_unit == _b->time_unit)                  &&
                 (_a->stop_on_failure == _b->stop_on_failure)      &&
                 (_a->max_failures == _b->max_failures)            &&
                 (_a->repeat == _b->repeat)                        &&
                 (_a->repeat_until == _b->repeat_until)            &&
                 (_a->update == _b->update)                        &&
                 (_a->timeout_ms == _b->timeout_ms)                &&
                 (_a->timeout_mode == _b->timeout_mode)            &&
                 (_a->listeners == _b->listeners)                  &&
                 (_a->hook_failure == _b->hook_failure)            &&
                 (_a->paused_tests == _b->paused_tests)            &&
                 (_a->array_diffs == _b->array_diffs)              &&
                 (_a->report_junit == _b->report_junit)            &&
                 (_a->break_on == _b->break_on)                    &&
                 (_a->keep_temp == _b->keep_temp)                  &&
                 (_a->leak_check == _b->leak_check)                &&
                 (_a->list == _b->list)                            &&
                 (_a->shuffle == _b->shuffle)                      &&
                 (_a->seed == _b->seed)                            &&
                 (_a->report_tap == _b->report_tap)                &&
                 (_a->report_json == _b->report_json)              &&
                 (_a->state == _b->state)                          &&
                 (_a->rerun_failed == _b->rerun_failed)            &&
                 (_a->failed_first == _b->failed_first)            &&
                 (_a->value_width == _b->value_width)              &&
                 (_a->xpass_fails == _b->xpass_fails)              &&
                 (_a->each == _b->each)                            &&
                 (_a->snapshot == _b->snapshot)                    &&
                 (d_internal_tests_test_suite_machine_text_eq(
                      _a->snapshot_path,
                      _b->snapshot_path))                          &&
                 (d_internal_tests_test_suite_machine_text_eq(
                      _a->snapshot_redact,
                      _b->snapshot_redact))                        &&
                 (_a->retries == _b->retries)                      &&
                 (_a->flaky_fails == _b->flaky_fails)              &&
                 (d_internal_tests_test_suite_machine_text_eq(
                      _a->quarantine,
                      _b->quarantine))                             &&
                 (d_internal_tests_test_suite_machine_text_eq(
                      _a->assume,
                      _b->assume))                                 &&
                 (d_internal_tests_test_suite_machine_text_eq(
                      _a->deny,
                      _b->deny))                                   &&
                 (_a->unknown_probe_fails ==
                      _b->unknown_probe_fails)                     &&
                 (_a->list_probes == _b->list_probes)              &&
                 (_a->jobs == _b->jobs)                            &&
                 (_a->jobs_mode == _b->jobs_mode)                  &&
                 (_a->jobs_report == _b->jobs_report)              &&
                 (_a->jobs_order == _b->jobs_order)                &&
                 (_a->progress == _b->progress)                    &&
                 (_a->durations == _b->durations)                  &&
                 (_a->focus_fails == _b->focus_fails)              &&
                 (_a->watch == _b->watch)                          &&
                 (d_internal_tests_test_suite_machine_text_eq(
                      _a->watch_paths,
                      _b->watch_paths))                            &&
                 (d_internal_tests_test_suite_machine_text_eq(
                      _a->watch_run,
                      _b->watch_run))                              &&
                 (_a->watch_interval_ms == _b->watch_interval_ms)  &&
                 (d_internal_tests_test_suite_machine_text_eq(
                      _a->shard,
                      _b->shard))                                  &&
                 (_a->shard_by == _b->shard_by)                    &&
                 (_a->shard_env == _b->shard_env)                  &&
                 (_a->list_format == _b->list_format)              &&
                 (_a->type_names == _b->type_names)                &&
                 (_a->clock_step_us == _b->clock_step_us)          &&
                 (_a->clock_rate == _b->clock_rate)                &&
                 (_a->clock_scope == _b->clock_scope)              &&
                 (_a->child == _b->child)                          &&
                 (_a->mock_calls == _b->mock_calls)                &&
                 (d_internal_tests_test_suite_machine_text_eq(
                      _a->transcript_shell,
                      _b->transcript_shell)) );
    }

    /*
    d_tests_test_suite_machine_schema
      The schema.
      Tests the following:
      - 65 rows, named as the options' members, in the documented order
      - each knob row's default is its knob's value, and names the knob; the
        texts, listeners, list, rerun_failed and list_probes have no knob
      - the seed takes 0 to 4294967295, its default the knob's
      - the ranges and the choices' names are the command line's
      - timeout_mode lists the modes built, and the rest as unbuilt
      - a frame declares the schema once; a second declaration is refused
    */
    bool
    d_tests_test_suite_machine_schema(void)
    {
        const struct dj_option_env_var*            vars    =
            d_test_suite_env_vars();
        struct dj_tests_test_suite_machine_storage storage;
        struct dj_option_env                       env;

        D_TEST_REQUIRE(vars != NULL);
        D_TEST_REQUIRE(D_TEST_SUITE_ENV_VAR_COUNT == 65u);

        // each row's name, in order, and whether it names a knob
        for (uint32_t i = 0; i < D_TEST_SUITE_ENV_VAR_COUNT; ++i)
        {
            const bool unknobbed = ( (i == 2u)       ||
                                     (i == 3u)       ||
                                     (i == 14u)      ||
                                     (i == 21u)      ||
                                     ( (i >= 24u) &&
                                       (i <= 28u) )  ||
                                     (i == 42u) );

            D_TEST_REQUIRE(
                strcmp(vars[i].name,
                       dj_internal_tests_test_suite_machine_names[i]) == 0);
            D_TEST_REQUIRE((vars[i].knob == NULL) == unknobbed);
        }

        D_TEST_REQUIRE(vars[0].integer == (int64_t)D_INTERNAL_TEST_SUITE_SHOW);
        D_TEST_REQUIRE(vars[0].name_count == 3u);
        D_TEST_REQUIRE(vars[4].name_count == 3u);
        D_TEST_REQUIRE(vars[6].name_count == 5u);
        D_TEST_REQUIRE(vars[6].integer ==
                       (int64_t)D_INTERNAL_TEST_SUITE_TIME_UNIT);
        D_TEST_REQUIRE( (vars[8].minimum == 0) &&
                        (vars[8].maximum == 2147483647) );
        D_TEST_REQUIRE( (vars[9].minimum == 1) &&
                        (vars[9].maximum == 1000000) );
        D_TEST_REQUIRE(vars[9].integer ==
                       (int64_t)D_INTERNAL_TEST_SUITE_REPEAT);
        D_TEST_REQUIRE(vars[10].name_count == 2u);
        D_TEST_REQUIRE( (vars[12].minimum == 0) &&
                        (vars[12].maximum == 86400000) );
        D_TEST_REQUIRE(vars[12].integer ==
                       (int64_t)D_INTERNAL_TEST_SUITE_TIMEOUT_MS);
        D_TEST_REQUIRE(vars[13].integer ==
                       (int64_t)D_INTERNAL_TEST_SUITE_TIMEOUT_MODE);
        D_TEST_REQUIRE(vars[13].name_count + vars[13].unbuilt_count == 3u);
        D_TEST_REQUIRE(vars[13].name_count ==
                       1u + (uint32_t)D_TEST_SUITE_HAS_WATCHDOG +
                            (uint32_t)D_TEST_SUITE_HAS_ISOLATE);
        D_TEST_REQUIRE(vars[14].integer == 1);
        D_TEST_REQUIRE(vars[15].name_count == 3u);
        D_TEST_REQUIRE(vars[16].name_count == 2u);
        D_TEST_REQUIRE( (vars[17].minimum == 1) &&
                        (vars[17].maximum == 64) );
        D_TEST_REQUIRE(vars[21].integer == 0);
        D_TEST_REQUIRE(vars[22].integer ==
                       (int64_t)D_INTERNAL_TEST_SUITE_SHUFFLE);
        D_TEST_REQUIRE( (vars[23].minimum == 0) &&
                        (vars[23].maximum == 4294967295) );
        D_TEST_REQUIRE(vars[23].integer ==
                       (int64_t)D_INTERNAL_TEST_SUITE_SEED);
        D_TEST_REQUIRE( (vars[36].minimum == 0) &&
                        (vars[36].maximum == 100) );
        D_TEST_REQUIRE(vars[36].integer ==
                       (int64_t)D_INTERNAL_TEST_SUITE_RETRIES);
        D_TEST_REQUIRE(vars[37].integer ==
                       (int64_t)D_INTERNAL_TEST_SUITE_FLAKY_FAILS);

        // the jobs: 0 to 256, the three choices' names, each its knob's
        D_TEST_REQUIRE( (vars[43].minimum == 0) &&
                        (vars[43].maximum == 256) );
        D_TEST_REQUIRE(vars[43].integer ==
                       (int64_t)D_INTERNAL_TEST_SUITE_JOBS);
        D_TEST_REQUIRE( (vars[44].name_count == 4u) &&
                        (vars[44].integer ==
                         (int64_t)D_INTERNAL_TEST_SUITE_JOBS_MODE) );
        D_TEST_REQUIRE( (vars[45].name_count == 2u) &&
                        (vars[45].integer ==
                         (int64_t)D_INTERNAL_TEST_SUITE_JOBS_REPORT) );
        D_TEST_REQUIRE( (vars[46].name_count == 2u) &&
                        (vars[46].integer ==
                         (int64_t)D_INTERNAL_TEST_SUITE_JOBS_ORDER) );

        D_TEST_REQUIRE(d_internal_tests_test_suite_machine_frame(&env,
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

        D_TEST_REQUIRE(d_internal_tests_test_suite_machine_frame(&env,
                                                                 &storage,
                                                                 true));
        D_TEST_REQUIRE(d_test_suite_options_from_env(&env,
                                                     D_OPTION_ENV_GLOBAL,
                                                     &read));
        D_TEST_REQUIRE(d_internal_tests_test_suite_machine_same(&read,
                                                                &knobs));

        D_TEST_REQUIRE(d_internal_tests_test_suite_machine_frame(&env,
                                                                 &storage,
                                                                 false));
        D_TEST_REQUIRE(d_test_suite_options_from_env(&env,
                                                     D_OPTION_ENV_GLOBAL,
                                                     &read));
        D_TEST_REQUIRE(d_internal_tests_test_suite_machine_same(&read,
                                                                &knobs));

        D_TEST_REQUIRE(d_test_suite_options_from_env(NULL,
                                                     D_OPTION_ENV_GLOBAL,
                                                     &read));
        D_TEST_REQUIRE(d_internal_tests_test_suite_machine_same(&read,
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
      - filter is borrowed from the frame; output reads as --output does:
        stderr is the stream, a path the output
    */
    bool
    d_tests_test_suite_machine_bound(void)
    {
        static const char* const lines[] =
        {
            "show=checks",          "table=false",
            "color=never",          "timing=true",
            "time_unit=us",         "stop_on_failure=true",
            "max_failures=4",       "repeat=9",
            "repeat_until=failure", "update=true",
            "filter=text",          "output=stderr",
            "timeout_ms=250",       "timeout_mode=after",
            "listeners=false",      "hook_failure=stop",
            "paused_tests=omit",    "array_diffs=3",
            "break_on=always",      "keep_temp=failed",
            "leak_check=true",      "list=true",
            "shuffle=true",         "seed=4294967295",
            "report_junit=j.xml",   "report_tap=-",
            "report_json=e.jsonl",  "state=s.state",
            "rerun_failed=true",    "failed_first=true",
            "value_width=40",       "xpass_fails=false",
            "each=loop",            "snapshot=pending",
            "snapshot_path={name}", "snapshot_redact=#=N",
            "retries=3",            "flaky_fails=true",
            "quarantine=net/*",     "assume=gpu,ipv6",
            "deny=root",            "unknown_probe_fails=true",
            "list_probes=true",     "jobs=0",
            "jobs_mode=child",      "jobs_report=ended",
            "jobs_order=run",       "progress=dots",
            "durations=7",          "focus_fails=true",
            "watch=true",           "watch_paths=src,inc",
            "watch_run=make",       "watch_interval=250",
            "shard=2/4",            "shard_by=time",
            "shard_env=false",      "list_format=json",
            "type_names=false",     "clock_step=250",
            "clock_rate=1500",      "clock_scope=process",
            "child=exec",           "mock_calls=fail",
            "transcript_shell=bash -e"
        };

        struct dj_tests_test_suite_machine_storage storage;
        struct dj_option_env                       env;
        struct dj_test_suite_options               read = {0};

        D_TEST_REQUIRE(d_internal_tests_test_suite_machine_frame(&env,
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
        D_TEST_REQUIRE(read.timeout_ms == 250u);
        D_TEST_REQUIRE(read.timeout_mode == D_TEST_SUITE_TIMEOUT_AFTER);
        D_TEST_REQUIRE(!read.listeners);
        D_TEST_REQUIRE(read.hook_failure == D_TEST_SUITE_HOOK_STOP);
        D_TEST_REQUIRE(read.paused_tests == D_TEST_SUITE_PAUSED_OMIT);
        D_TEST_REQUIRE(read.array_diffs == 3u);
        D_TEST_REQUIRE(read.break_on == D_TEST_SUITE_BREAK_ALWAYS);
        D_TEST_REQUIRE(read.keep_temp == D_TEST_SUITE_KEEP_TEMP_FAILED);
        D_TEST_REQUIRE(read.leak_check);
        D_TEST_REQUIRE(read.list);
        D_TEST_REQUIRE(read.shuffle);
        D_TEST_REQUIRE(read.seed == 4294967295u);
        D_TEST_REQUIRE( (read.report_junit) &&
                        (strcmp(read.report_junit,
                                "j.xml") == 0) );
        D_TEST_REQUIRE( (read.report_tap) &&
                        (strcmp(read.report_tap,
                                "-") == 0) );
        D_TEST_REQUIRE( (read.report_json) &&
                        (strcmp(read.report_json,
                                "e.jsonl") == 0) );
        D_TEST_REQUIRE( (read.state) &&
                        (strcmp(read.state,
                                "s.state") == 0) );
        D_TEST_REQUIRE(read.rerun_failed);
        D_TEST_REQUIRE(read.failed_first);
        D_TEST_REQUIRE(read.value_width == 40u);
        D_TEST_REQUIRE(!read.xpass_fails);
        D_TEST_REQUIRE(read.each == D_TEST_EACH_LOOP);
        D_TEST_REQUIRE(read.snapshot == D_TEST_SNAPSHOT_PENDING);
        D_TEST_REQUIRE(strcmp(read.snapshot_path, "{name}") == 0);
        D_TEST_REQUIRE(strcmp(read.snapshot_redact, "#=N") == 0);
        D_TEST_REQUIRE(read.retries == 3u);
        D_TEST_REQUIRE(read.flaky_fails);
        D_TEST_REQUIRE(strcmp(read.quarantine, "net/*") == 0);
        D_TEST_REQUIRE(strcmp(read.assume, "gpu,ipv6") == 0);
        D_TEST_REQUIRE(strcmp(read.deny, "root") == 0);
        D_TEST_REQUIRE(read.unknown_probe_fails);
        D_TEST_REQUIRE(read.list_probes);
        D_TEST_REQUIRE(read.jobs == (size_t)D_TEST_JOBS_CORES);
        D_TEST_REQUIRE(read.jobs_mode == D_TEST_JOBS_CHILD);
        D_TEST_REQUIRE(read.jobs_report == D_TEST_JOBS_ENDED);
        D_TEST_REQUIRE(read.jobs_order == D_TEST_JOBS_RUN);
        D_TEST_REQUIRE(read.progress == D_TEST_SUITE_PROGRESS_DOTS);
        D_TEST_REQUIRE(read.durations == 7u);
        D_TEST_REQUIRE(read.focus_fails);
        D_TEST_REQUIRE(read.watch);
        D_TEST_REQUIRE(strcmp(read.watch_paths, "src,inc") == 0);
        D_TEST_REQUIRE(strcmp(read.watch_run, "make") == 0);
        D_TEST_REQUIRE(read.watch_interval_ms == 250u);
        D_TEST_REQUIRE(strcmp(read.shard, "2/4") == 0);
        D_TEST_REQUIRE(read.shard_by == D_TEST_SUITE_SHARD_BY_TIME);
        D_TEST_REQUIRE(!read.shard_env);
        D_TEST_REQUIRE(read.list_format == D_TEST_SUITE_LIST_JSON);
        D_TEST_REQUIRE(!read.type_names);
        D_TEST_REQUIRE(read.clock_step_us == 250u);
        D_TEST_REQUIRE(read.clock_rate == 1500u);
        D_TEST_REQUIRE(read.clock_scope == D_TEST_CLOCK_PROCESS);
        D_TEST_REQUIRE(read.child == D_TEST_CHILD_EXEC);
        D_TEST_REQUIRE(read.mock_calls == D_TEST_MOCK_CALLS_FAIL);
        D_TEST_REQUIRE(strcmp(read.transcript_shell, "bash -e") == 0);

        D_TEST_REQUIRE(d_option_env_put(&env,
                                        "output=report.txt").is_ok);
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
      - a repeat of 0 or above a million, a negative max_failures, a time
        limit below 0 or above a day, and array_diffs outside 1 to 64 are
        refused when bound
      - a choice that names none of its values is refused
      - a time limit's mode the build has not got is refused by name, as a
        policy, not as an unknown value
      - what was refused leaves the knob's value in force
    */
    bool
    d_tests_test_suite_machine_refused(void)
    {
        static const char* const refused[] =
        {
            "repeat=0",            "repeat=1000001",
            "max_failures=-1",     "color=blue",
            "time_unit=hours",     "repeat_until=never",
            "show=everything",     "timeout_ms=-1",
            "timeout_ms=86400001", "timeout_mode=sometimes",
            "hook_failure=retry",  "paused_tests=hide",
            "array_diffs=0",       "array_diffs=65",
            "break_on=sometimes",  "keep_temp=forever",
            "leak_check=maybe",    "list=perhaps",
            "shuffle=often",       "seed=-1",
            "seed=4294967296"
        };

        struct dj_tests_test_suite_machine_storage storage;
        struct dj_option_env                       env;
        struct dj_test_suite_options               knobs = {0};
        struct dj_test_suite_options               read  = {0};
        struct dj_option_result                    r;

        d_test_suite_options_init(&knobs);

        D_TEST_REQUIRE(d_internal_tests_test_suite_machine_frame(&env,
                                                                 &storage,
                                                                 true));

        // each binding refused
        for (size_t i = 0; i < sizeof(refused) / sizeof(refused[0]); ++i)
        {
            D_TEST_REQUIRE(!d_option_env_put(&env,
                                             refused[i]).is_ok);
        }

        // the modes not built, refused as such
#if !D_TEST_SUITE_HAS_WATCHDOG
        r = d_option_env_put(&env,
                             "timeout_mode=watchdog");
        D_TEST_REQUIRE(d_internal_tests_test_suite_machine_status(r) ==
                       (int32_t)D_OPTION_STATUS_POLICY_REJECTED);
#endif  // !D_TEST_SUITE_HAS_WATCHDOG
#if !D_TEST_SUITE_HAS_ISOLATE
        r = d_option_env_put(&env,
                             "timeout_mode=isolate");
        D_TEST_REQUIRE(d_internal_tests_test_suite_machine_status(r) ==
                       (int32_t)D_OPTION_STATUS_POLICY_REJECTED);
#endif  // !D_TEST_SUITE_HAS_ISOLATE
        r = d_option_env_put(&env,
                             "timeout_mode=sometimes");
        D_TEST_REQUIRE(d_internal_tests_test_suite_machine_status(r) !=
                       (int32_t)D_OPTION_STATUS_POLICY_REJECTED);

        D_TEST_REQUIRE(d_test_suite_options_from_env(&env,
                                                     D_OPTION_ENV_GLOBAL,
                                                     &read));
        D_TEST_REQUIRE(d_internal_tests_test_suite_machine_same(&read,
                                                                &knobs));

        return true;
    }

    // dj_tests_test_suite_machine_vars
    //   struct: a pretend environment: names and their values.
    struct dj_tests_test_suite_machine_vars
    {
        const char* const* names;
        const char* const* values;
        size_t             count;
    };

    /**
     * @brief Reads one variable of a pretend environment, as
     *        fn_option_env_getenv does.
     *
     * @param[in]  _context  the dj_tests_test_suite_machine_vars.
     * @param[in]  _name     the variable's name.
     * @param[out] _value    receives its value and a NUL.
     * @param[in]  _size     the room in `_value`.
     * @param[out] _length   receives its length.
     * @return 1 when set, 0 when not, -1 when `_size` is too small.
     */
    static int32_t
    d_internal_tests_test_suite_machine_getenv(
        void*       _context,
        const char* _name,
        char*       _value,
        size_t      _size,
        size_t*     _length
    )
    {
        const struct dj_tests_test_suite_machine_vars* const vars =
            (const struct dj_tests_test_suite_machine_vars*)_context;

        // each pretend variable
        for (size_t i = 0; i < vars->count; ++i)
        {
            if (strcmp(vars->names[i],
                       _name) == 0)
            {
                const size_t length = strlen(vars->values[i]);

                *_length = length;

                // no room: say how much
                if ( (!_value) ||
                     (_size <= length) )
                {
                    return -1;
                }

                memcpy(_value,
                       vars->values[i],
                       length + 1u);

                return 1;
            }
        }

        return 0;
    }

    /*
    d_tests_test_suite_machine_djin
      The djin `test`.
      Tests the following:
      - it is one frame, named "test", that declares the run's rows and the
        counters' four
      - it is added to a registry once; a second time is a duplicate
      - a full name binds it: test.color, test.counter_step
      - the environment's DJINTERP_TEST_* reach it once it is registered
      - it reads as a run's options and as a tally's
      - taken out, it is in no registry: taking it out again is refused
    */
    bool
    d_tests_test_suite_machine_djin(void)
    {
        static const char* const names[]  =
        {
            "DJINTERP_TEST_TIMEOUT_MS", "DJINTERP_TEST_HOOK_FAILURE"
        };
        static const char* const values[] =
        {
            "40",                       "fail"
        };
        static struct dj_option_env_registry registry;

        struct dj_tests_test_suite_machine_vars vars    =
            { names, values, sizeof(names) / sizeof(names[0]) };
        struct dj_option_env_registry* const    program =
            d_option_env_registry();
        struct dj_option_env* const             djin    = d_test_suite_djin();
        struct dj_test_suite_options            read    = {0};
        struct dj_test_tally_options            tally   = {0};
        bool                                    was     = false;

        D_TEST_REQUIRE(djin != NULL);
        D_TEST_REQUIRE(d_test_suite_djin() == djin);

        // both schemas, by their names
        D_TEST_REQUIRE(d_option_env_find(djin,
                                         "show",
                                         4u).is_ok);
        D_TEST_REQUIRE(d_option_env_find(djin,
                                         "array_diffs",
                                         11u).is_ok);
        D_TEST_REQUIRE(d_option_env_find(djin,
                                         "counter_step",
                                         12u).is_ok);

        // the run registered it with the program's registry: out of it
        was = (d_option_env_registry_find(program,
                                          "test",
                                          4u) == djin);

        if (was)
        {
            D_TEST_REQUIRE(d_test_suite_unregister().is_ok);
        }

        D_TEST_REQUIRE(d_internal_tests_test_suite_machine_status(
                           d_test_suite_unregister()) ==
                       (int32_t)D_OPTION_STATUS_KEY_ABSENT);

        // a registry of the test's own, with a pretend environment
        D_TEST_REQUIRE(d_option_env_registry_init(&registry,
                                                  "program").is_ok);
        D_TEST_REQUIRE(d_option_env_registry_set_getenv(
                           &registry,
                           d_internal_tests_test_suite_machine_getenv,
                           &vars).is_ok);
        D_TEST_REQUIRE(d_test_suite_register(&registry).is_ok);
        D_TEST_REQUIRE(d_option_env_registry_find(&registry,
                                                  "test",
                                                  4u) == djin);
        D_TEST_REQUIRE(d_internal_tests_test_suite_machine_status(
                           d_test_suite_register(&registry)) ==
                       (int32_t)D_OPTION_STATUS_KEY_DUPLICATE);

        // by full name, and from the environment
        D_TEST_REQUIRE(d_option_env_registry_put(
                           &registry,
                           "test.color=never",
                           D_OPTION_ENV_SOURCE_PROGRAM).is_ok);
        D_TEST_REQUIRE(d_option_env_registry_put(
                           &registry,
                           "test.counter_step=3",
                           D_OPTION_ENV_SOURCE_PROGRAM).is_ok);
        D_TEST_REQUIRE(d_option_env_import(djin,
                                           "DJINTERP_TEST_").is_ok);

        D_TEST_REQUIRE(d_test_suite_options_from_env(djin,
                                                     D_OPTION_ENV_GLOBAL,
                                                     &read));
        D_TEST_REQUIRE(read.color == D_TEST_SUITE_COLOR_NEVER);
        D_TEST_REQUIRE(read.timeout_ms == 40u);
        D_TEST_REQUIRE(read.hook_failure == D_TEST_SUITE_HOOK_FAIL);
        D_TEST_REQUIRE(d_test_tally_options_from_env(djin,
                                                     D_OPTION_ENV_GLOBAL,
                                                     &tally));
        D_TEST_REQUIRE(tally.counter.step == 3);

        // out, and out again
        D_TEST_REQUIRE(d_test_suite_unregister().is_ok);
        D_TEST_REQUIRE(d_option_env_registry_find(&registry,
                                                  "test",
                                                  4u) == NULL);
        D_TEST_REQUIRE(d_internal_tests_test_suite_machine_status(
                           d_test_suite_unregister()) ==
                       (int32_t)D_OPTION_STATUS_KEY_ABSENT);

        // back where the run put it
        if (was)
        {
            D_TEST_REQUIRE(d_test_suite_register(NULL).is_ok);
        }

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

    bool
    d_tests_test_suite_machine_djin(void)
    {
        D_TEST_SKIP("built without D_CFG_TEST_MACHINE");

        return true;
    }


#endif  // D_INTERNAL_TEST_SUITE_MACHINE && RE_STD_HAS_INT64
