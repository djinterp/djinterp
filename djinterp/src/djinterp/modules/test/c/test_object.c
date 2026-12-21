/*******************************************************************************
* djinterp [test]                                                  test_object.c
*
*   Implementation of the shared node kernel. Compiled by both languages from
* this one source.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/test/c/test_object.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.31
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/test/c/test_object.h"  // corresponding header
// std
#include <stddef.h>  // NULL
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/modules/test/c/test_common.h"  // dj_test_status
#include "../../../../../inc/djinterp/modules/test/config/c/cfg_test_object.h"  // the knobs


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE NODE
//==============================================================================
//   metadata was a section of this file and is now test_metadata.c
// (revision.md §6), taking the d_test_metadata_* definitions and its key
// equality with it. Nothing below calls into the metadata module: that is the
// cut, and it was exactly one call site, d_test_object_init's last line, which
// used to read `return d_test_metadata_init(&_object->metadata);`.

/*
d_test_object_init
  The cut: this used to end by initializing the node's metadata, the single
call through which the node reached into that module. The node holds none
now, so a fresh node is three scalars and nothing else to set.
*/
enum dj_test_object_result
d_test_object_init(
    struct dj_test_object* _object
)
{
    if (_object == NULL)
    {
        return D_TEST_OBJECT_INVALID;
    }

    _object->status      = (dj_test_status)D_TEST_STATUS_PENDING;
    _object->type_id     = (dj_test_type_id)0;
    _object->callable_id = (dj_test_callable_id)0;

    return D_TEST_OBJECT_OK;
}

/*
d_test_object_init_typed
  d_test_object_init, then the type, so the two can never disagree about what
an untyped node is.
*/
enum dj_test_object_result
d_test_object_init_typed(
    struct dj_test_object* _object,
    dj_test_type_id        _type_id
)
{
    const enum dj_test_object_result result = d_test_object_init(_object);

    if (result == D_TEST_OBJECT_OK)
    {
        _object->type_id = _type_id;
    }

    return result;
}

/*
d_test_object_evaluate
  The verdict is not stored. It went in beside the status until the two
proved never to be independent, and it is now read back out of the status by
d_test_object_result_of.
*/
enum dj_test_object_result
d_test_object_evaluate(
    struct dj_test_object* _object,
    int                    _result
)
{
    if (_object == NULL)
    {
        return D_TEST_OBJECT_INVALID;
    }

    _object->status = (_result != 0)
                      ? (dj_test_status)D_TEST_STATUS_PASSED
                      : (dj_test_status)D_TEST_STATUS_FAILED;

    return D_TEST_OBJECT_OK;
}

/*
d_test_object_set_status
  This comment used to defend a second member. It read that setting the
status must not rewrite the boolean result, because "a runner that recomputed
the result from a status would invent a verdict for a test it never ran".
The concern was real and the conclusion was backwards: not having a verdict
and inventing one are different things, and the member it protected held a
stale verdict rather than an independent one. The status now carries the
outcome alone, and a test that never ran reports pending, skipped or error,
none of which reads as passed.
*/
enum dj_test_object_result
d_test_object_set_status(
    struct dj_test_object* _object,
    dj_test_status         _status
)
{
    if (_object == NULL)
    {
        return D_TEST_OBJECT_INVALID;
    }

#if D_INTERNAL_TEST_OBJECT_VALIDATE_STATUS
    _object->status = d_test_status_is_valid(_status)
                      ? _status
                      : (dj_test_status)D_TEST_STATUS_ERROR;
#else
    _object->status = _status;
#endif

    return D_TEST_OBJECT_OK;
}

/*
d_test_object_set_type_id
  A plain store; any type is a type.
*/
enum dj_test_object_result
d_test_object_set_type_id(
    struct dj_test_object* _object,
    dj_test_type_id        _type_id
)
{
    if (_object == NULL)
    {
        return D_TEST_OBJECT_INVALID;
    }

    _object->type_id = _type_id;

    return D_TEST_OBJECT_OK;
}

/*
d_test_object_set_callable_id
  A plain store; D_TEST_NO_CALLABLE clears the deferred work.
*/
enum dj_test_object_result
d_test_object_set_callable_id(
    struct dj_test_object* _object,
    dj_test_callable_id    _id
)
{
    if (_object == NULL)
    {
        return D_TEST_OBJECT_INVALID;
    }

    _object->callable_id = _id;

    return D_TEST_OBJECT_OK;
}

/*
d_test_object_result_of
  Derived, not stored. `passed` is the only status that asserts a true
verdict: failed is false by definition, and pending, skipped and error are
all states in which no verdict was reached, which this returns as false
because the function's contract is "did this test pass", not "is this test's
outcome known". A caller that needs to tell "ran and disagreed" from "never
ran" reads the status, which is why the status is what the node keeps. Null
yields false for the same reason.
*/
bool
d_test_object_result_of(
    const struct dj_test_object* _object
)
{
    return ( (_object != NULL) &&
             (_object->status == (dj_test_status)D_TEST_STATUS_PASSED) );
}

/*
d_test_object_status
  Null reads as error: a status nobody can find is the case error exists
for.
*/
dj_test_status
d_test_object_status(
    const struct dj_test_object* _object
)
{
    return (_object != NULL)
           ? _object->status
           : (dj_test_status)D_TEST_STATUS_ERROR;
}

/*
d_test_object_passed
  d_test_object_result_of's answer as an int, for a caller that counts.
*/
int
d_test_object_passed(
    const struct dj_test_object* _object
)
{
    return ( (_object != NULL) &&
             (_object->status == (dj_test_status)D_TEST_STATUS_PASSED) );
}

/*
d_test_object_is_deferred
  Deferred work is any callable but the reserved zero.
*/
int
d_test_object_is_deferred(
    const struct dj_test_object* _object
)
{
    return ( (_object != NULL) &&
             (_object->callable_id != D_TEST_NO_CALLABLE) );
}

/*
d_test_object_result_name
  A parity record carries the name, never the integer.
*/
const char*
d_test_object_result_name(
    enum dj_test_object_result _result
)
{
    switch (_result)
    {
        case D_TEST_OBJECT_OK:
            return "ok";

        case D_TEST_OBJECT_FULL:
            return "full";

        case D_TEST_OBJECT_INVALID:
            return "invalid";

        case D_TEST_OBJECT_REPLACED:
            return "replaced";

        default:
            break;
    }

    return "unknown";
}


//==============================================================================
// 2.  CONSTRUCTION HELPERS
//==============================================================================

/*
d_test_make
  Built through the node's own operations, so a leaf made here and one made
by hand cannot differ.
*/
struct dj_test_object
d_test_make(
    dj_test_type_id _type_id,
    int             _result
)
{
    struct dj_test_object object = D_TEST_OBJECT_INIT;

    d_test_object_init(&object);
    object.type_id = _type_id;
    d_test_object_evaluate(&object,
                           _result);

    return object;
}

/*
d_test_make_interior
  Interior nodes stay pending. Their status is a fold over their children,
computed by the walk, and stamping one here would be the node claiming a fact
of position, the thing this module does not do.
*/
struct dj_test_object
d_test_make_interior(
    dj_test_type_id _type_id
)
{
    struct dj_test_object object = D_TEST_OBJECT_INIT;

    d_test_object_init(&object);
    object.type_id = _type_id;

    return object;
}

D_EXTERN_C_END
