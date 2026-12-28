/*******************************************************************************
* djinterp [test]                                       test_object_tests_node.c
*
* test_object.h's suite, block "node": the shared test node's operations and
* its two construction helpers.
*   A node holds a status, a type and a deferred callable's id, and nothing
* else; its verdict is read out of its status. Every operation takes a NULL
* node and says so, and every read gives a NULL node an answer.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_object_tests_node.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "./test_object_tests.h"  // corresponding header

// std
#include <string.h>  // strcmp, memset


/*
d_internal_tests_test_object_is_init
  Whether a node is D_TEST_OBJECT_INIT's, but for its type.
*/
static bool
d_internal_tests_test_object_is_init(
    const struct dj_test_object* _object,
    dj_test_type_id              _type_id
)
{
    return ( (_object->status == D_TEST_STATUS_PENDING)  &&
             (_object->type_id == _type_id)              &&
             (_object->callable_id == D_TEST_NO_CALLABLE) );
}

/*
d_tests_test_object_init
  The two ways of making a node agree with the initialiser.
  Tests the following:
  - D_TEST_OBJECT_INIT is pending, untyped and with no deferred work
  - init makes a dirtied node that, and init_typed that with its type
  - both refuse a NULL node
*/
bool
d_tests_test_object_init(void)
{
    const struct dj_test_object empty = D_TEST_OBJECT_INIT;
    struct dj_test_object       node;

    D_TEST_REQUIRE(d_internal_tests_test_object_is_init(&empty, 0));

    memset(&node, 0x7f, sizeof(node));
    D_TEST_REQUIRE(d_test_object_init(&node) == D_TEST_OBJECT_OK);
    D_TEST_REQUIRE(d_internal_tests_test_object_is_init(&node, 0));

    memset(&node, 0x7f, sizeof(node));
    D_TEST_REQUIRE(d_test_object_init_typed(&node,
                                            (dj_test_type_id)5) ==
                   D_TEST_OBJECT_OK);
    D_TEST_REQUIRE(d_internal_tests_test_object_is_init(&node,
                                                        (dj_test_type_id)5));

    D_TEST_REQUIRE(d_test_object_init(NULL) == D_TEST_OBJECT_INVALID);
    D_TEST_REQUIRE(d_test_object_init_typed(NULL,
                                            (dj_test_type_id)5) ==
                   D_TEST_OBJECT_INVALID);

    return true;
}

/*
d_tests_test_object_evaluate
  A verdict is stored as a status, which is where it is read from.
  Tests the following:
  - nonzero, 1 and -1 alike, passes; zero fails
  - a NULL node is refused
*/
bool
d_tests_test_object_evaluate(void)
{
    struct dj_test_object node = D_TEST_OBJECT_INIT;

    D_TEST_REQUIRE(d_test_object_evaluate(&node, 1) == D_TEST_OBJECT_OK);
    D_TEST_REQUIRE(node.status == D_TEST_STATUS_PASSED);

    D_TEST_REQUIRE(d_test_object_evaluate(&node, 0) == D_TEST_OBJECT_OK);
    D_TEST_REQUIRE(node.status == D_TEST_STATUS_FAILED);

    D_TEST_REQUIRE(d_test_object_evaluate(&node, -1) == D_TEST_OBJECT_OK);
    D_TEST_REQUIRE(node.status == D_TEST_STATUS_PASSED);

    D_TEST_REQUIRE(d_test_object_evaluate(NULL, 1) == D_TEST_OBJECT_INVALID);

    return true;
}

/*
d_tests_test_object_set_status
  A status is kept as given; one outside the set is stored as error, which a
test build always does (D_INTERNAL_TEST_OBJECT_VALIDATE_STATUS).
  Tests the following:
  - each of the five statuses is kept
  - -1 and D_TEST_STATUS_COUNT are stored as error
  - a NULL node is refused
*/
bool
d_tests_test_object_set_status(void)
{
    struct dj_test_object node = D_TEST_OBJECT_INIT;

    for (int32_t status = 0; status < D_TEST_STATUS_COUNT; status++)
    {
        D_TEST_REQUIRE(d_test_object_set_status(&node,
                                                (dj_test_status)status) ==
                       D_TEST_OBJECT_OK);
        D_TEST_REQUIRE(node.status == (dj_test_status)status);
    }

#if D_INTERNAL_TEST_OBJECT_VALIDATE_STATUS
    D_TEST_REQUIRE(d_test_object_set_status(&node,
                                            (dj_test_status)-1) ==
                   D_TEST_OBJECT_OK);
    D_TEST_REQUIRE(node.status == D_TEST_STATUS_ERROR);

    (void)d_test_object_set_status(&node, D_TEST_STATUS_PASSED);
    D_TEST_REQUIRE(d_test_object_set_status(&node,
                                            (dj_test_status)
                                                D_TEST_STATUS_COUNT) ==
                   D_TEST_OBJECT_OK);
    D_TEST_REQUIRE(node.status == D_TEST_STATUS_ERROR);
#endif  // D_INTERNAL_TEST_OBJECT_VALIDATE_STATUS

    D_TEST_REQUIRE(d_test_object_set_status(NULL,
                                            D_TEST_STATUS_PASSED) ==
                   D_TEST_OBJECT_INVALID);

    return true;
}

/*
d_tests_test_object_setters
  The type and the deferred work, each set alone.
  Tests the following:
  - the type is kept, and the status and callable are untouched
  - the callable is kept, and D_TEST_NO_CALLABLE clears it
  - both refuse a NULL node
*/
bool
d_tests_test_object_setters(void)
{
    struct dj_test_object node = D_TEST_OBJECT_INIT;

    D_TEST_REQUIRE(d_test_object_set_type_id(&node,
                                             (dj_test_type_id)9) ==
                   D_TEST_OBJECT_OK);
    D_TEST_REQUIRE(node.type_id == (dj_test_type_id)9);
    D_TEST_REQUIRE(node.status == D_TEST_STATUS_PENDING);
    D_TEST_REQUIRE(node.callable_id == D_TEST_NO_CALLABLE);

    D_TEST_REQUIRE(d_test_object_set_callable_id(&node,
                                                 (dj_test_callable_id)3) ==
                   D_TEST_OBJECT_OK);
    D_TEST_REQUIRE(node.callable_id == (dj_test_callable_id)3);
    D_TEST_REQUIRE(node.type_id == (dj_test_type_id)9);

    D_TEST_REQUIRE(d_test_object_set_callable_id(&node,
                                                 D_TEST_NO_CALLABLE) ==
                   D_TEST_OBJECT_OK);
    D_TEST_REQUIRE(node.callable_id == D_TEST_NO_CALLABLE);

    D_TEST_REQUIRE(d_test_object_set_type_id(NULL,
                                             (dj_test_type_id)9) ==
                   D_TEST_OBJECT_INVALID);
    D_TEST_REQUIRE(d_test_object_set_callable_id(NULL,
                                                 (dj_test_callable_id)3) ==
                   D_TEST_OBJECT_INVALID);

    return true;
}

/*
d_tests_test_object_reads
  What a node says, read back.
  Tests the following:
  - result_of and passed are true only for passed: not for failed, nor for
    pending, skipped or error, where no passing verdict was reached
  - status gives the status, and error for a NULL node
  - is_deferred is 1 only with a callable
  - a NULL node has not passed and has no deferred work
*/
bool
d_tests_test_object_reads(void)
{
    struct dj_test_object node = D_TEST_OBJECT_INIT;

    for (int32_t status = 0; status < D_TEST_STATUS_COUNT; status++)
    {
        const bool passed = (status == D_TEST_STATUS_PASSED);

        (void)d_test_object_set_status(&node, (dj_test_status)status);
        D_TEST_REQUIRE(d_test_object_result_of(&node) == passed);
        D_TEST_REQUIRE(d_test_object_passed(&node) == (passed ? 1 : 0));
        D_TEST_REQUIRE(d_test_object_status(&node) == (dj_test_status)status);
    }

    D_TEST_REQUIRE(d_test_object_is_deferred(&node) == 0);
    (void)d_test_object_set_callable_id(&node, (dj_test_callable_id)1);
    D_TEST_REQUIRE(d_test_object_is_deferred(&node) == 1);

    D_TEST_REQUIRE(!d_test_object_result_of(NULL));
    D_TEST_REQUIRE(d_test_object_passed(NULL) == 0);
    D_TEST_REQUIRE(d_test_object_status(NULL) == D_TEST_STATUS_ERROR);
    D_TEST_REQUIRE(d_test_object_is_deferred(NULL) == 0);

    return true;
}

/*
d_tests_test_object_result_names
  A result is recorded by name.
  Tests the following:
  - ok, full, invalid and replaced have their names
  - D_TEST_OBJECT_RESULT_COUNT and -1 are "unknown"
*/
bool
d_tests_test_object_result_names(void)
{
    D_TEST_REQUIRE(strcmp(d_test_object_result_name(D_TEST_OBJECT_OK),
                          "ok") == 0);
    D_TEST_REQUIRE(strcmp(d_test_object_result_name(D_TEST_OBJECT_FULL),
                          "full") == 0);
    D_TEST_REQUIRE(strcmp(d_test_object_result_name(D_TEST_OBJECT_INVALID),
                          "invalid") == 0);
    D_TEST_REQUIRE(strcmp(d_test_object_result_name(D_TEST_OBJECT_REPLACED),
                          "replaced") == 0);
    D_TEST_REQUIRE(strcmp(d_test_object_result_name(
                              (enum dj_test_object_result)
                                  D_TEST_OBJECT_RESULT_COUNT),
                          "unknown") == 0);
    D_TEST_REQUIRE(strcmp(d_test_object_result_name(
                              (enum dj_test_object_result)-1),
                          "unknown") == 0);

    return true;
}

/*
d_tests_test_object_make
  The construction helpers.
  Tests the following:
  - d_test_make gives a typed leaf that passed or failed, with no deferred
    work
  - d_test_make_interior gives a typed node that is pending, since its status
    is its children's fold
*/
bool
d_tests_test_object_make(void)
{
    const struct dj_test_object pass     = d_test_make((dj_test_type_id)2, 1);
    const struct dj_test_object fail     = d_test_make((dj_test_type_id)2, 0);
    const struct dj_test_object interior =
        d_test_make_interior((dj_test_type_id)4);

    D_TEST_REQUIRE(pass.status == D_TEST_STATUS_PASSED);
    D_TEST_REQUIRE(pass.type_id == (dj_test_type_id)2);
    D_TEST_REQUIRE(pass.callable_id == D_TEST_NO_CALLABLE);
    D_TEST_REQUIRE(fail.status == D_TEST_STATUS_FAILED);
    D_TEST_REQUIRE(d_internal_tests_test_object_is_init(&interior,
                                                        (dj_test_type_id)4));

    return true;
}
