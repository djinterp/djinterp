/*******************************************************************************
* djinterp [memory]                                       memory_tests_arena.cpp
*
* The memory suite, block "arena": arena.hpp's arena, over a buffer and over
* a source, its typed allocation, its marks, DArenaScope, the reuse of the
* regions a scope or a reset gives back, and an arena whose configuration the
* kernel refused.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/memory/memory_tests_arena.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.11
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./memory_tests.hpp"  // corresponding header

// std
#include <cstring>  // std::memcmp, std::memset, std::strcmp
#include <utility>  // std::move


NS_DJINTERP
NS_TESTING

#if (D_INTERNAL_ARENA_MARKS == 1)
/**
 * @brief Allocates inside a scope and leaves it early or late; either
 *        way the scope must rewind.
 *
 * @param[in,out] _arena     the arena.
 * @param[in]     _is_early  whether to leave after the first allocation.
 * @return `true` when every allocation was served.
 */
static
bool
memory_tests_scoped_work(
    DArena& _arena,
    bool    _is_early
)
{
    DArenaScope scope(_arena);

    // the first allocation was refused
    if (!_arena.allocate(64))
    {
        return false;
    }

    // the early exit
    if (_is_early)
    {
        return true;
    }

    return (_arena.allocate(64) != D_NULLPTR);
}
#endif  // D_INTERNAL_ARENA_MARKS

/*
tests_memory_arena_buffer
  An arena over a caller's buffer.
  Tests the following:
  - it gives aligned bytes from inside the buffer, in one region
  - used and remaining add up to the capacity, which fits in the buffer
  - past its capacity it refuses, and allocate_ex says it is exhausted
  - reset gives every byte back
*/
bool
tests_memory_arena_buffer()
{
    alignas(16) static unsigned char storage[1024] = { 0 };
    DArena                            a(storage,
                                       static_cast<DMemSize>(sizeof(storage)));
    unsigned char*                   bytes = D_NULLPTR;
    DMemBlock                        block = {};

    D_TEST_REQUIRE(a.capacity() > 0);
    D_TEST_REQUIRE(a.capacity() <= sizeof(storage));

    bytes = static_cast<unsigned char*>(a.allocate(10,
                                                   16));
    D_TEST_REQUIRE(bytes != D_NULLPTR);
    D_TEST_REQUIRE( (bytes >= storage) && (bytes < storage + sizeof(storage)) );
    D_TEST_REQUIRE(is_aligned(bytes,
                              16));
    D_TEST_REQUIRE(a.used() >= 10);
    D_TEST_REQUIRE(a.used() + a.remaining() == a.capacity());
    D_TEST_REQUIRE(a.region_count() == 1);
#if (D_INTERNAL_ARENA_OWNS == 1)
    D_TEST_REQUIRE(a.owns(bytes));
    D_TEST_REQUIRE(!a.owns(&block));
#endif  // D_INTERNAL_ARENA_OWNS

    D_TEST_REQUIRE(a.allocate(a.capacity() + 1) == D_NULLPTR);
    D_TEST_REQUIRE(a.allocate_ex(sizeof(storage) * 2,
                                 8,
                                 block) == D_MEM_ERR_EXHAUSTED);

    a.reset();
    D_TEST_REQUIRE(a.used() == 0);
    D_TEST_REQUIRE(a.allocate(a.capacity() / 2) != D_NULLPTR);

    return true;
}

/*
tests_memory_arena_growth
  An arena over a source.
  Tests the following:
  - it obtains nothing until asked, then grows by regions
  - every byte it gave stays writable as it grows
  - reset keeps the regions; trim keeps one; release keeps none
  - a ceiling refuses what would pass it
*/
bool
tests_memory_arena_growth()
{
    DArena          a(DMemorySource::default_source(),
                     256);
    DArena          capped(DMemorySource::default_source(),
                          256,
                          1024);
    unsigned char* blocks[32] = {};
    DMemStats      stats      = {};

    D_TEST_REQUIRE(a.region_count() == 0);

    // enough to need more than one region
    for (int i = 0; i < 32; ++i)
    {
        blocks[i] = static_cast<unsigned char*>(a.allocate(200,
                                                           8));
        D_TEST_REQUIRE(blocks[i] != D_NULLPTR);
        std::memset(blocks[i],
                    i,
                    200);
    }

    D_TEST_REQUIRE(a.region_count() > 1);
    D_TEST_REQUIRE( (blocks[0][199] == 0) && (blocks[31][0] == 31) );
    stats = a.stats();
#if (D_INTERNAL_MEM_STATS == 1)
    D_TEST_REQUIRE(stats.bytes_reserved >= 32 * 200);
    D_TEST_REQUIRE(stats.acquire_count == 32);
#else
    // a build without the tally (DJINTERP_MEM_TALLY off): a zeroed block
    D_TEST_REQUIRE(stats.acquire_count == 0);
#endif  // D_INTERNAL_MEM_STATS

    a.reset();
    D_TEST_REQUIRE(a.used() == 0);
    D_TEST_REQUIRE(a.region_count() > 1);

    a.trim();
    D_TEST_REQUIRE(a.region_count() <= 1);

    a.release();
    D_TEST_REQUIRE(a.region_count() == 0);
    D_TEST_REQUIRE(a.allocate(16) != D_NULLPTR);

    D_TEST_REQUIRE(capped.allocate(4096) == D_NULLPTR);
    D_TEST_REQUIRE(capped.allocate(100) != D_NULLPTR);

    return true;
}

/*
tests_memory_arena_objects
  Typed allocation.
  Tests the following:
  - allocate_object and allocate_array align to the type
  - an array whose byte count would wrap is refused
  - create forwards its arguments; create_array value-initializes each
  - duplicate and duplicate_string copy into the arena
*/
bool
tests_memory_arena_objects()
{
    DArena              a;
    DMemoryTestsThing* thing  = D_NULLPTR;
    int*               ints   = D_NULLPTR;
    DMemoryTestsThing* made   = D_NULLPTR;
    int*               zeros  = D_NULLPTR;
    const int          before = DMemoryTestsCounted::live();
    const char         text[] = "hello arena";
    char*              copy   = D_NULLPTR;
    void*              bytes  = D_NULLPTR;

    thing = a.allocate_object<DMemoryTestsThing>();
    ints  = a.allocate_array<int>(10);
    D_TEST_REQUIRE( (thing != D_NULLPTR) && (ints != D_NULLPTR) );
    D_TEST_REQUIRE(is_aligned(thing,
                              align_of<DMemoryTestsThing>::value));
    D_TEST_REQUIRE(is_aligned(ints,
                              align_of<int>::value));
    D_TEST_REQUIRE(a.allocate_array<int>(D_MEM_SIZE_MAX / 2) == D_NULLPTR);

    made = a.create<DMemoryTestsThing>(7u);
    D_TEST_REQUIRE(made != D_NULLPTR);
    D_TEST_REQUIRE( (made->m_tag == 7u) && (made->m_value == 7.0) );

    zeros = a.create_array<int>(5);
    D_TEST_REQUIRE(zeros != D_NULLPTR);
    D_TEST_REQUIRE( (zeros[0] == 0) && (zeros[4] == 0) );

    {
        DMemoryTestsCounted* counted =
            a.create_array<DMemoryTestsCounted>(3);

        D_TEST_REQUIRE(counted != D_NULLPTR);
        D_TEST_REQUIRE(DMemoryTestsCounted::live() == before + 3);

        // an arena frees bytes, not objects: the caller runs destructors
        for (int i = 0; i < 3; ++i)
        {
            counted[i].~DMemoryTestsCounted();
        }

        D_TEST_REQUIRE(DMemoryTestsCounted::live() == before);
    }

    bytes = a.duplicate(text,
                        sizeof(text));
    copy  = a.duplicate_string(text);
    D_TEST_REQUIRE( (bytes != D_NULLPTR) && (bytes != text) );
    D_TEST_REQUIRE(std::memcmp(bytes,
                               text,
                               sizeof(text)) == 0);
    D_TEST_REQUIRE(copy != D_NULLPTR);
    D_TEST_REQUIRE(std::strcmp(copy,
                               text) == 0);

    return true;
}

/*
tests_memory_arena_marks
  Marks.
  Tests the following:
  - rewinding to a mark restores the cursor exactly: the next allocation is
    the same address
  - a mark taken before growth rewinds across regions
  - a mark from elsewhere is refused, where validation is built
*/
bool
tests_memory_arena_marks()
{
#if (D_INTERNAL_ARENA_MARKS == 1)
    DArena          a(DMemorySource::default_source(),
                     256);
    void*          first  = D_NULLPTR;
    void*          second = D_NULLPTR;

    D_TEST_REQUIRE(a.allocate(32) != D_NULLPTR);

    const ::dj_arena_mark mark = a.mark();
    const DMemSize        used = a.used();

    first = a.allocate(128,
                       8);
    D_TEST_REQUIRE(first != D_NULLPTR);
    D_TEST_REQUIRE(a.rewind(mark) == D_MEM_OK);
    D_TEST_REQUIRE(a.used() == used);
    second = a.allocate(128,
                        8);
    D_TEST_REQUIRE(second == first);

    D_TEST_REQUIRE(a.rewind(mark) == D_MEM_OK);

    // past one region and back
    for (int i = 0; i < 20; ++i)
    {
        D_TEST_REQUIRE(a.allocate(200) != D_NULLPTR);
    }

    D_TEST_REQUIRE(a.rewind(mark) == D_MEM_OK);
    D_TEST_REQUIRE(a.allocate(128,
                              8) == first);

#   if (D_INTERNAL_ARENA_VALIDATE_MARKS == 1)
    {
        ::dj_arena_mark bogus;
        char            elsewhere[64] = {};

        bogus.region = reinterpret_cast< ::dj_arena_region* >(
                           static_cast<void*>(elsewhere));
        bogus.used   = 0;
        D_TEST_REQUIRE(a.rewind(bogus) == D_MEM_ERR_FOREIGN);
    }
#   endif  // D_INTERNAL_ARENA_VALIDATE_MARKS
#else
    D_TEST_SKIP("built without D_CFG_ARENA_MARKS");
#endif  // D_INTERNAL_ARENA_MARKS

    return true;
}

/*
tests_memory_arena_scope
  DArenaScope.
  Tests the following:
  - leaving a scope, late or early, rewinds what it allocated
  - a dismissed scope keeps it
*/
bool
tests_memory_arena_scope()
{
#if (D_INTERNAL_ARENA_MARKS == 1)
    DArena    a;
    DMemSize used = 0;

    D_TEST_REQUIRE(a.allocate(16) != D_NULLPTR);
    used = a.used();

    D_TEST_REQUIRE(memory_tests_scoped_work(a,
                                            false));
    D_TEST_REQUIRE(a.used() == used);
    D_TEST_REQUIRE(memory_tests_scoped_work(a,
                                            true));
    D_TEST_REQUIRE(a.used() == used);

    {
        DArenaScope scope(a);

        D_TEST_REQUIRE(a.allocate(64) != D_NULLPTR);
        scope.dismiss();
    }

    D_TEST_REQUIRE(a.used() > used);
#else
    D_TEST_SKIP("built without D_CFG_ARENA_MARKS");
#endif  // D_INTERNAL_ARENA_MARKS

    return true;
}

/*
tests_memory_arena_lifetime
  Moving an arena.
  Tests the following:
  - a moved-to arena holds the regions and the bytes in them
  - the moved-from arena is empty, and usable
  - move assignment releases the destination's own regions first
*/
bool
tests_memory_arena_lifetime()
{
    DArena a;
    char* text = D_NULLPTR;

    text = a.duplicate_string("moved");
    D_TEST_REQUIRE(text != D_NULLPTR);

    {
        DArena b(std::move(a));

        D_TEST_REQUIRE(b.region_count() == 1);
        D_TEST_REQUIRE(std::strcmp(text,
                                   "moved") == 0);
#if (D_INTERNAL_ARENA_OWNS == 1)
        D_TEST_REQUIRE(b.owns(text));
#endif  // D_INTERNAL_ARENA_OWNS
        D_TEST_REQUIRE(a.region_count() == 0);
        D_TEST_REQUIRE(a.used() == 0);
        D_TEST_REQUIRE(a.allocate(8) != D_NULLPTR);

        a = std::move(b);
        D_TEST_REQUIRE(b.region_count() == 0);
        D_TEST_REQUIRE(std::strcmp(text,
                                   "moved") == 0);
    }

    D_TEST_REQUIRE(a.region_count() == 1);

    return true;
}

/*
tests_memory_arena_reuse
  The regions a scope or a reset gives back serve what follows, through the
face. Every request to the source adds a region, so a pass that asks the
source for nothing leaves the region count and the capacity as they were.
  Tests the following:
  - a DArenaScope in a loop adds no region after the first pass
  - a reset loop after it adds none either
  - a request of half of what remaining reports after a reset is served
    without adding one
*/
bool
tests_memory_arena_reuse()
{
#if ( (D_INTERNAL_ARENA_CHAIN == 1) && \
      (D_INTERNAL_ARENA_MARKS == 1) )
    DArena   a(DMemorySource::default_source(),
               4096);
    DMemSize regions  = 0;
    DMemSize capacity = 0;

    // the same work in each pass, given back by the scope
    for (int pass = 0; pass < 8; ++pass)
    {
        DArenaScope scope(a);

        // the pass's blocks, enough for several regions
        for (int i = 0; i < 64; ++i)
        {
            D_TEST_REQUIRE(a.allocate(4096) != D_NULLPTR);
        }

        // the first pass sets what every later one must match
        if (pass == 0)
        {
            regions  = a.region_count();
            capacity = a.capacity();
        }
    }

    D_TEST_REQUIRE(regions > 1);
    D_TEST_REQUIRE( (a.region_count() == regions) &&
                    (a.capacity() == capacity) );

    // the same work in each cycle, given back by a reset
    for (int cycle = 0; cycle < 8; ++cycle)
    {
        // the cycle's blocks
        for (int i = 0; i < 64; ++i)
        {
            D_TEST_REQUIRE(a.allocate(4096) != D_NULLPTR);
        }

        a.reset();
    }

    D_TEST_REQUIRE( (a.region_count() == regions) &&
                    (a.capacity() == capacity) );
    D_TEST_REQUIRE(a.allocate(a.remaining() / 2) != D_NULLPTR);
    D_TEST_REQUIRE(a.capacity() == capacity);
#else
    D_TEST_SKIP("built without chaining or marks");
#endif  // D_INTERNAL_ARENA_CHAIN, D_INTERNAL_ARENA_MARKS

    return true;
}

/*
tests_memory_arena_refused
  An arena whose configuration the kernel refuses: a constructor cannot
return the status, so the arena it makes must be safe.
  Tests the following:
  - an alignment that is no power of two makes an arena that is not valid,
    allocates nothing, and is destroyed safely
  - a buffer too small for a region does the same, and the buffer is left
    alone
*/
bool
tests_memory_arena_refused()
{
    ::dj_arena_config    config  = ::d_arena_config_default();
    static unsigned char tiny[8] = { 0 };

    config.align = 3;

    {
        DArena a(config);

        D_TEST_REQUIRE(!::d_arena_is_valid(&a));
        D_TEST_REQUIRE(a.allocate(16) == D_NULLPTR);
    }

    std::memset(tiny,
                0x6B,
                sizeof(tiny));

    {
        DArena b(tiny,
                 static_cast<DMemSize>(sizeof(tiny)));

        D_TEST_REQUIRE(!::d_arena_is_valid(&b));
        D_TEST_REQUIRE(b.allocate(1) == D_NULLPTR);
    }

    D_TEST_REQUIRE( (tiny[0] == 0x6B) &&
                    (tiny[7] == 0x6B) );

    return true;
}

NS_END  // testing
NS_END  // djinterp
