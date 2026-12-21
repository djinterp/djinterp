/*******************************************************************************
* djinterp [memory]                                     memory_tests_release.cpp
*
* The pool's reading of a second release (cfg_pool.h, section 6): each
* reading against a double release, a write into a released slot's rear band
* and an overrun of a live slot; the knob's default; a pool's own setting;
* and, in a build with D_CFG_POOL_MACHINE, the schema row and its readings
* by name. A reading whose checks a build lacks is refused, at init and by
* name.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/memory/memory_tests_release.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.23
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "./memory_tests.hpp"  // corresponding header

// std
#include <cstring>  // std::memset

#if (D_INTERNAL_POOL_MACHINE == 1)
    // djinterp
    #include "djinterp/c/option/option_env.h"  // the machine's frame
#endif  // D_INTERNAL_POOL_MACHINE


NS_DJINTERP
NS_TESTING

// D_TESTS_POOL_BANDS / D_TESTS_POOL_WALK
//   macro: 1 when the build has the guard bands, or the free-list walk.
#define D_TESTS_POOL_BANDS  (D_INTERNAL_MEM_REDZONE == 1)
#define D_TESTS_POOL_WALK   (D_INTERNAL_POOL_DOUBLE_FREE_CHECK == 1)

/*
release_case
  Makes a pool with _reading, acquires a slot and runs one case against it:
0, released twice; 1, released, its rear band's first byte written, then
released again; 2, its rear band's first byte written while live, then
released. Returns the last release's status, or the init's when init fails.
*/
static enum dj_mem_status
release_case(
    uint8_t _reading,
    int     _case
)
{
    struct dj_pool        pool;
    struct dj_pool_config config = d_pool_config_default(32,
                                                         8);
    enum dj_mem_status    status = D_MEM_OK;

    config.slots_per_block = 4;
    config.double_release  = _reading;

    status = d_pool_init(&pool,
                         &config);

    if (status != D_MEM_OK)
    {
        return status;
    }

    unsigned char* const slot = static_cast<unsigned char*>(
                                    d_pool_acquire(&pool));

    if (_case != 2)
    {
        (void)d_pool_release_slot(&pool,
                                  slot);
    }

    if (_case != 0)
    {
        slot[32] = 0x00;  // the rear band's first byte
    }

    status = d_pool_release_slot(&pool,
                                 slot);
    d_pool_release(&pool);

    return status;
}

/*
tests_memory_pool_double_release
  Each reading, against each case, where the build has its checks; refused
at init where it doesn't.
  Tests the following:
  - BANDS_FIRST: a double release CORRUPT; a write into a released slot's
    rear band CORRUPT; an overrun of a live slot CORRUPT
  - FREE_LIST_FIRST: RELEASED, RELEASED, CORRUPT (FOREIGN-free, the bands
    whole for a live slot, where they are built)
  - EXACT: RELEASED, CORRUPT, CORRUPT
  - a reading whose checks aren't built: INVALID at init
  - a value that is no reading: INVALID at init
*/
bool
tests_memory_pool_double_release()
{
#if D_TESTS_POOL_BANDS
    D_TEST_EXPECT(release_case(D_POOL_DOUBLE_RELEASE_BANDS_FIRST, 0) ==
                  D_MEM_ERR_CORRUPT);
    D_TEST_EXPECT(release_case(D_POOL_DOUBLE_RELEASE_BANDS_FIRST, 1) ==
                  D_MEM_ERR_CORRUPT);
    D_TEST_EXPECT(release_case(D_POOL_DOUBLE_RELEASE_BANDS_FIRST, 2) ==
                  D_MEM_ERR_CORRUPT);
#else
    D_TEST_EXPECT(release_case(D_POOL_DOUBLE_RELEASE_BANDS_FIRST, 0) ==
                  D_MEM_ERR_INVALID);
#endif

#if D_TESTS_POOL_WALK
    D_TEST_EXPECT(release_case(D_POOL_DOUBLE_RELEASE_FREE_LIST_FIRST, 0) ==
                  D_MEM_ERR_RELEASED);
    D_TEST_EXPECT(release_case(D_POOL_DOUBLE_RELEASE_FREE_LIST_FIRST, 1) ==
                  D_MEM_ERR_RELEASED);
#   if D_TESTS_POOL_BANDS
    D_TEST_EXPECT(release_case(D_POOL_DOUBLE_RELEASE_FREE_LIST_FIRST, 2) ==
                  D_MEM_ERR_CORRUPT);
#   endif
#else
    D_TEST_EXPECT(release_case(D_POOL_DOUBLE_RELEASE_FREE_LIST_FIRST, 0) ==
                  D_MEM_ERR_INVALID);
#endif

#if D_TESTS_POOL_BANDS && D_TESTS_POOL_WALK
    D_TEST_EXPECT(release_case(D_POOL_DOUBLE_RELEASE_EXACT, 0) ==
                  D_MEM_ERR_RELEASED);
    D_TEST_EXPECT(release_case(D_POOL_DOUBLE_RELEASE_EXACT, 1) ==
                  D_MEM_ERR_CORRUPT);
    D_TEST_EXPECT(release_case(D_POOL_DOUBLE_RELEASE_EXACT, 2) ==
                  D_MEM_ERR_CORRUPT);
#else
    D_TEST_EXPECT(release_case(D_POOL_DOUBLE_RELEASE_EXACT, 0) ==
                  D_MEM_ERR_INVALID);
#endif

    D_TEST_EXPECT(release_case(9, 0) == D_MEM_ERR_INVALID);

    return true;
}

/*
tests_memory_pool_release_setting
  The knob's default, and a pool's own setting.
  Tests the following:
  - d_pool_config_default names no reading (0)
  - a pool made from it takes the knob's: EXACT with both checks, the one
    check's reading with one, 0 with neither
  - a pool that names a reading it has keeps it
*/
bool
tests_memory_pool_release_setting()
{
    struct dj_pool        pool;
    struct dj_pool_config config = d_pool_config_default(16,
                                                         8);

    D_TEST_REQUIRE(config.double_release == D_POOL_DOUBLE_RELEASE_DEFAULT);
    D_TEST_REQUIRE(d_pool_init(&pool,
                               &config) == D_MEM_OK);

#if D_TESTS_POOL_BANDS && D_TESTS_POOL_WALK
    D_TEST_EXPECT(d_pool_double_release(&pool) ==
                  D_POOL_DOUBLE_RELEASE_EXACT);
#elif D_TESTS_POOL_WALK
    D_TEST_EXPECT(d_pool_double_release(&pool) ==
                  D_POOL_DOUBLE_RELEASE_FREE_LIST_FIRST);
#elif D_TESTS_POOL_BANDS
    D_TEST_EXPECT(d_pool_double_release(&pool) ==
                  D_POOL_DOUBLE_RELEASE_BANDS_FIRST);
#else
    D_TEST_EXPECT(d_pool_double_release(&pool) == 0);
#endif

    D_TEST_EXPECT(d_pool_double_release(&pool) ==
                  D_INTERNAL_POOL_DOUBLE_RELEASE);
    d_pool_release(&pool);

#if D_TESTS_POOL_WALK
    config.double_release = D_POOL_DOUBLE_RELEASE_FREE_LIST_FIRST;

    D_TEST_REQUIRE(d_pool_init(&pool,
                               &config) == D_MEM_OK);
    D_TEST_EXPECT(d_pool_double_release(&pool) ==
                  D_POOL_DOUBLE_RELEASE_FREE_LIST_FIRST);
    d_pool_release(&pool);
#endif

    return true;
}

#if (D_INTERNAL_POOL_MACHINE == 1)
    // release_machine_storage
    //   struct: room for one frame that declares the pool's schema.
    D_OPTION_ENV_DECLARE(release_machine_storage,
                         4,
                         D_POOL_ENV_VAR_COUNT,
                         64);
#endif  // D_INTERNAL_POOL_MACHINE

/*
tests_memory_pool_release_machine
  The machine's row, in a build with D_CFG_POOL_MACHINE; skipped otherwise.
  Tests the following:
  - the row is double_release, its default the knob's reading, naming the
    knob
  - a frame that binds nothing leaves a configuration's 0, so the pool takes
    the knob's
  - a reading the build has, bound by name, reaches the configuration and
    the pool
  - a reading it doesn't have is refused by name, POLICY_REJECTED, and the
    configuration keeps what it had
*/
bool
tests_memory_pool_release_machine()
{
#if (D_INTERNAL_POOL_MACHINE == 1)
    const struct dj_option_env_var* const vars  = d_pool_env_vars();
    release_machine_storage               store = D_OPTION_ENV_STORAGE_INIT;
    struct dj_option_env                  env;
    struct dj_pool_config                 config = d_pool_config_default(16,
                                                                         8);
    struct dj_pool                        pool;

    D_TEST_REQUIRE(std::strcmp(vars[0].name,
                               "double_release") == 0);
    D_TEST_REQUIRE(vars[0].integer == D_INTERNAL_POOL_DOUBLE_RELEASE);
    D_TEST_REQUIRE(std::strcmp(vars[0].knob,
                               "D_CFG_POOL_DOUBLE_RELEASE") == 0);

    D_TEST_REQUIRE(D_OPTION_ENV_VIEW(&env,
                                     store).is_ok);
    D_TEST_REQUIRE(d_option_env_declare_all(&env,
                                            vars,
                                            D_POOL_ENV_VAR_COUNT).is_ok);

    // nothing bound: the row's default, the knob's reading
    D_TEST_REQUIRE(d_pool_config_from_env(&env,
                                          D_OPTION_ENV_GLOBAL,
                                          &config));
    D_TEST_EXPECT(config.double_release == D_INTERNAL_POOL_DOUBLE_RELEASE);

#   if D_TESTS_POOL_WALK
    // a reading the build has, by name
    D_TEST_REQUIRE(d_option_env_put(&env,
                                    "double_release=free_list_first").is_ok);
    D_TEST_REQUIRE(d_pool_config_from_env(&env,
                                          D_OPTION_ENV_GLOBAL,
                                          &config));
    D_TEST_EXPECT(config.double_release ==
                  D_POOL_DOUBLE_RELEASE_FREE_LIST_FIRST);
    D_TEST_REQUIRE(d_pool_init(&pool,
                               &config) == D_MEM_OK);
    D_TEST_EXPECT(d_pool_double_release(&pool) ==
                  D_POOL_DOUBLE_RELEASE_FREE_LIST_FIRST);
    d_pool_release(&pool);
#   endif

#   if !(D_TESTS_POOL_BANDS && D_TESTS_POOL_WALK)
    // a reading it doesn't have: refused by name
    {
        const struct dj_option_result refused =
            d_option_env_put(&env,
                             "double_release=exact");

        D_TEST_EXPECT(!refused.is_ok);
        D_TEST_EXPECT(refused.payload.error ==
                      (int32_t)D_OPTION_STATUS_POLICY_REJECTED);
    }
#   endif

    (void)pool;

    return true;
#else
    D_TEST_SKIP("built without D_CFG_POOL_MACHINE");
#endif  // D_INTERNAL_POOL_MACHINE
}

NS_END  // testing
NS_END  // djinterp
