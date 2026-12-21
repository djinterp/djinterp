/*******************************************************************************
* djinterp [test]                                                test_metadata.c
*
*   Implementation of the DTest metadata container. Compiled by both languages
* from this one source. Extracted from test_object.c (revision.md §6).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/test/c/test_metadata.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.10
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/test/c/test_metadata.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/modules/test/c/test_object.h"  // dj_test_object_result
#include "../../../../../inc/djinterp/modules/test/config/c/cfg_test_metadata.h"  // the knobs


//   nothing to compile when the module is off. The translation unit stays in
// every kernels line rather than being dropped per knob: a build system that
// adds or removes a file depending on a config is a second place that config
// has to be right, and an empty object file is cheaper than that.
#if D_INTERNAL_TEST_METADATA

D_EXTERN_C_BEGIN

/**
 * @brief Says whether two keys are the same key.
 *
 * @param[in] _a  one key.
 * @param[in] _b  the other.
 * @return 1 when they are equal, else 0.
 *
 * Key equality is one comparison, and it stays a named function. The key was
 * a const char* compared character by character; it is now an interned
 * dj_test_key_id compared with ==. The body is a single expression, and
 * inlining it at the three call sites would be shorter.
 *   It stays because it is the one place key equality is defined. A future
 * change (a tombstone value, a case-folded namespace, a generation counter in
 * the high bits) lands here rather than in three loops that have to be found.
 * The differential harness also anchors an injection on this function; an
 * equality rule spread across three call sites cannot be injected once.
 */
static
int
d_internal_test_key_equal(
    dj_test_key_id _a,
    dj_test_key_id _b
)
{
    return (_a == _b) ? 1 : 0;
}

/*
d_test_metadata_init
  Sets each member as D_TEST_METADATA_INIT spells it.
*/
enum dj_test_object_result
d_test_metadata_init(
    struct dj_test_metadata* _metadata
)
{
    if (_metadata == NULL)
    {
        return D_TEST_OBJECT_INVALID;
    }

    _metadata->rows     = NULL;
    _metadata->count    = 0;
    _metadata->capacity = 0;

    return D_TEST_OBJECT_OK;
}

/*
d_test_metadata_bind
  Binding empties the container: rows from storage it no longer points at
cannot be read.
*/
enum dj_test_object_result
d_test_metadata_bind(
    struct dj_test_metadata* _metadata,
    struct dj_test_kv*       _storage,
    size_t                   _capacity
)
{
    if ( (_metadata == NULL) ||
         ( (_storage == NULL) &&
           (_capacity != 0) ) )
    {
        return D_TEST_OBJECT_INVALID;
    }

    _metadata->rows     = _storage;
    _metadata->capacity = _capacity;
    _metadata->count    = 0;

    return D_TEST_OBJECT_OK;
}

/*
d_test_metadata_set
  With D_INTERNAL_TEST_METADATA_REPLACE the scan for an existing key comes
first, so a full container can still replace; without it, set() only
appends.
*/
enum dj_test_object_result
d_test_metadata_set(
    struct dj_test_metadata* _metadata,
    dj_test_key_id           _key,
    void*                    _value
)
{
    if ( (_metadata == NULL) ||
         (_key == D_TEST_NO_KEY) )
    {
        return D_TEST_OBJECT_INVALID;
    }

#if D_INTERNAL_TEST_METADATA_REPLACE
    for (size_t i = 0; i < _metadata->count; ++i)
    {
        if (d_internal_test_key_equal(_metadata->rows[i].key,
                                      _key))
        {
            _metadata->rows[i].value = _value;

            return D_TEST_OBJECT_REPLACED;
        }
    }
#endif

    if (_metadata->count >= _metadata->capacity)
    {
        return D_TEST_OBJECT_FULL;
    }

    _metadata->rows[_metadata->count].key   = _key;
    _metadata->rows[_metadata->count].value = _value;
    _metadata->count                       += 1;

    return D_TEST_OBJECT_OK;
}

/*
d_test_metadata_get
  A null container reads as empty, so get() returns the miss, the same answer
an empty-but-bound container gives below, and the same answer the delivered
kernel gave. revision.md 6's table briefly said otherwise; that entry was
wrong and has been reverted at the source.
  The stored value is returned as it is, including null. This used to map a
null value onto the miss string, so get() never returned null, and a row
present with no value was indistinguishable from a miss only by intent. With
a void* value there is nothing to map onto: MISS is null. A row whose value
is null still counts as present, and contains() is now the only way to tell
it from an absent key, not merely the documented way.
*/
void*
d_test_metadata_get(
    const struct dj_test_metadata* _metadata,
    dj_test_key_id                 _key
)
{
    if ( (_metadata == NULL) ||
         (_key == D_TEST_NO_KEY) )
    {
        return D_TEST_METADATA_MISS;
    }

    for (size_t i = 0; i < _metadata->count; ++i)
    {
        if (d_internal_test_key_equal(_metadata->rows[i].key,
                                      _key))
        {
            return _metadata->rows[i].value;
        }
    }

    return D_TEST_METADATA_MISS;
}

/*
d_test_metadata_contains
  The same scan as get(), answering only whether a row was found.
*/
int
d_test_metadata_contains(
    const struct dj_test_metadata* _metadata,
    dj_test_key_id                 _key
)
{
    if ( (_metadata == NULL) ||
         (_key == D_TEST_NO_KEY) )
    {
        return 0;
    }

    for (size_t i = 0; i < _metadata->count; ++i)
    {
        if (d_internal_test_key_equal(_metadata->rows[i].key,
                                      _key))
        {
            return 1;
        }
    }

    return 0;
}

/*
d_test_metadata_count
  A null container reads as empty.
*/
size_t
d_test_metadata_count(
    const struct dj_test_metadata* _metadata
)
{
    return (_metadata != NULL)
           ? _metadata->count
           : 0;
}

/*
d_test_metadata_row
  Rows are in insertion order, so an index is a position in that order.
*/
const struct dj_test_kv*
d_test_metadata_row(
    const struct dj_test_metadata* _metadata,
    size_t                         _index
)
{
    if ( (_metadata == NULL) ||
         (_index >= _metadata->count) )
    {
        return NULL;
    }

    return &_metadata->rows[_index];
}

D_EXTERN_C_END


#endif  // D_INTERNAL_TEST_METADATA
