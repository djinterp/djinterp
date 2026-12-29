/*******************************************************************************
* djinterp [memory]                                                    t_cpp.cpp
*
*   C++ parity and cost-law harness. Checks that every wrapper's base subobject
* sits at offset zero, and drives the SAME operation through both faces to
* confirm the C++ tier computes what the C core computes - earlier, not
* differently.
*
*   Build (from the repo root):
*     cc  src/djinterp/c/memory/mem_common.c \
*         src/djinterp/c/memory/mem_source.c \
*         src/djinterp/c/memory/arena.c \
*         src/djinterp/c/memory/pool.c \
*         src/djinterp/cpp/memory/test/t_cpp.cpp -o t_cpp
*   No -I is required: every include is repo-root relative.
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/cpp/memory/test/t_cpp.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.28
*******************************************************************************/

/*   C++ parity harness.
 *   Two questions, and only two:
 *
 *     1. THE COST LAW. Does every wrapper add zero bytes? Most of this is
 *        answered by static_assert inside the headers - compiling this file
 *        at all proves those. The runtime checks here cover what a
 *        static_assert cannot: that the base subobject sits at offset zero,
 *        so a wrapper pointer and a kernel pointer are the same address.
 *
 *     2. PARITY. Does the C++ face compute the same thing as the C core, or
 *        merely something that looks right? Each section below drives the
 *        SAME operation through both faces and compares the observable
 *        results - addresses, counts, geometry - rather than trusting that
 *        a forwarding call must agree.
 */
// FLOOR, FOR NOW: below C++11 this test is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
// (it includes core/memory, whose headers need C++11, so the gate comes
// before every include)
#include "../../../../../inc/djinterp/env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
#include <cstdio>
#include <cstring>
#include <list>
#include <map>
#include <vector>

#include "../../../../../inc/djinterp/cpp/memory/arena.hpp"
#include "../../../../../inc/djinterp/cpp/memory/pool.hpp"
#include "../../../../../inc/djinterp/cpp/memory/pool_allocator.hpp"


using namespace djinterp;

static int fails   = 0;
static int skipped = 0;

// D_TESTS_CHECK
//   macro: counts a condition that does not hold, says where, and goes on.
#define D_TESTS_CHECK(_cond)                                                   \
    do                                                                         \
    {                                                                          \
        if (!(_cond))                                                          \
        {                                                                      \
            std::printf("  FAIL %s:%d  %s\n", __FILE__, __LINE__, #_cond);     \
            ++fails;                                                           \
        }                                                                      \
    } while (0)

// thing
//   struct: an object with a strict alignment and a tag to know it by.
struct thing
{
    double   d;
    void*    p;
    unsigned tag;

    /**
     * @brief A thing tagged 0.
     */
    thing()
        : d(0.0),
          p(nullptr),
          tag(0)
    {}

    /**
     * @brief A thing with a tag.
     *
     * @param[in] _t  the tag.
     */
    explicit thing(
        unsigned _t
    )
        : d(static_cast<double>(_t)),
          p(nullptr),
          tag(_t)
    {}
};

// live_things
//   variable: how many counted objects live.
static int live_things = 0;

// counted
//   struct: an object that counts itself while it lives.
struct counted
{
    int value;

    /**
     * @brief An object more.
     *
     * @param[in] _v  its value.
     */
    explicit counted(
        int _v
    )
        : value(_v)
    {
        ++live_things;
    }

    /**
     * @brief An object fewer.
     */
    ~counted()
    {
        --live_things;
    }
};

/* ------------------------------------------------------------------------ */
/*  1.  the cost law, at run time                                           */
/* ------------------------------------------------------------------------ */
/*
test_cost_law
  The cost law, at run time: a wrapper and its kernel are one address and one
size.
*/
static
void
test_cost_law()
{
    DArena          a;
    DRawPool       rp(32, 8);
    DPool<thing>    tp;
    DMemorySource  ms;

    /* the base subobject must be at offset zero: a wrapper pointer and a
       kernel pointer are then literally the same address, which is what makes
       passing a wrapper to a C entry point free rather than a conversion */
    D_TESTS_CHECK(static_cast<void*>(&a)  == static_cast<void*>(
                      static_cast< ::dj_arena* >(&a)));
    D_TESTS_CHECK(static_cast<void*>(&rp) == static_cast<void*>(
                      static_cast< ::dj_pool* >(&rp)));
    D_TESTS_CHECK(static_cast<void*>(&tp) == static_cast<void*>(
                      static_cast< ::dj_pool* >(&tp)));
    D_TESTS_CHECK(static_cast<void*>(&ms) == static_cast<void*>(
                      static_cast< ::dj_mem_source* >(&ms)));

    /* and the sizes agree, which the headers also assert statically */
    D_TESTS_CHECK(sizeof(DArena)       == sizeof(::dj_arena));
    D_TESTS_CHECK(sizeof(DRawPool)    == sizeof(::dj_pool));
    D_TESTS_CHECK(sizeof(DPool<thing>) == sizeof(::dj_pool));

    std::printf("  sizeof: dj_arena=%zu arena=%zu | dj_pool=%zu pool<thing>=%zu"
                " | dj_mem_source=%zu\n",
                sizeof(::dj_arena), sizeof(DArena),
                sizeof(::dj_pool), sizeof(DPool<thing>),
                sizeof(::dj_mem_source));

    return;
}

/* ------------------------------------------------------------------------ */
/*  2.  parity: the same arena driven through both faces                    */
/* ------------------------------------------------------------------------ */
/*
test_arena_parity
  One arena driven through both faces, call for call.
*/
static
void
test_arena_parity()
{
    static char buf_c[16384];
    static char buf_cpp[16384];

    ::dj_arena c_arena;
    DArena     cpp_arena(buf_cpp, static_cast<DMemSize>(sizeof(buf_cpp)));

    D_TESTS_CHECK(::d_arena_init_buffer(&c_arena, buf_c,
                                        static_cast<DMemSize>(sizeof(buf_c))) ==
                  D_MEM_OK);

    /* identical geometry from identical inputs */
    D_TESTS_CHECK(::d_arena_capacity(&c_arena) == cpp_arena.capacity());

    /* identical allocation sequence -> identical OFFSETS. Not identical
       addresses: the two buffers are elsewhere. Offsets are the observable
       that parity actually claims. */
    for (int i = 0; i < 50; ++i)
    {
        DMemSize bytes = static_cast<DMemSize>((i * 7) % 61) + 1;
        DMemSize align = static_cast<DMemSize>(1u << (i % 5));

        void* from_c   = ::d_arena_allocate(&c_arena, bytes, align);
        void* from_cpp = cpp_arena.allocate(bytes, align);

        D_TESTS_CHECK(from_c != nullptr);
        D_TESTS_CHECK(from_cpp != nullptr);

        if (from_c && from_cpp)
        {
            D_TESTS_CHECK((static_cast<char*>(from_c) - buf_c) ==
                          (static_cast<char*>(from_cpp) - buf_cpp));
        }
    }

    D_TESTS_CHECK(::d_arena_used(&c_arena) == cpp_arena.used());

    ::d_arena_release(&c_arena);

    return;
}

/* ------------------------------------------------------------------------ */
/*  3.  parity: pool geometry computed early vs computed late               */
/* ------------------------------------------------------------------------ */
/*
test_pool_geometry_parity
  A pool's geometry, computed as it is compiled and as it runs, is the
same.
*/
static
void
test_pool_geometry_parity()
{
    /*   DPool<T> supplies sizeof(T) and alignof(T) at translation time; the C
     * kernel is told them at run time. The claim is that the two arrive at
     * the SAME stride and alignment - earlier, not differently. */
    ::dj_pool_config c_cfg = ::d_pool_config_default(
        static_cast<DMemSize>(sizeof(thing)),
        static_cast<DMemSize>(alignof(thing)));

    ::dj_pool c_pool;
    D_TESTS_CHECK(::d_pool_init(&c_pool, &c_cfg) == D_MEM_OK);

    DPool<thing> cpp_pool;

    D_TESTS_CHECK(::d_pool_slot_size(&c_pool)  == cpp_pool.slot_size());
    D_TESTS_CHECK(::d_pool_slot_align(&c_pool) == cpp_pool.slot_align());

    /* and the geometry helpers agree with the pools they describe */
    D_TESTS_CHECK(::d_pool_align_for(static_cast<DMemSize>(alignof(thing)),
                                     D_POOL_POLICY_FREE_LIST) ==
                  cpp_pool.slot_align());

    /* identical acquire sequences yield identical INDICES */
    for (int i = 0; i < 40; ++i)
    {
        void*  from_c   = ::d_pool_acquire(&c_pool);
        thing* from_cpp = cpp_pool.acquire();

        D_TESTS_CHECK(from_c != nullptr);
        D_TESTS_CHECK(from_cpp != nullptr);

#if (D_INTERNAL_POOL_OWNS == 1)
        if (from_c && from_cpp)
        {
            D_TESTS_CHECK(::d_pool_index_of(&c_pool, from_c) ==
                          ::d_pool_index_of(&cpp_pool, from_cpp));
        }
#endif
    }

    D_TESTS_CHECK(::d_pool_size(&c_pool)     == cpp_pool.size());
    D_TESTS_CHECK(::d_pool_capacity(&c_pool) == cpp_pool.capacity());

    ::d_pool_release(&c_pool);

    return;
}

/* ------------------------------------------------------------------------ */
/*  4.  the capability the kernel cannot have: object lifetime              */
/* ------------------------------------------------------------------------ */
/*
test_object_lifetime
  What the kernel cannot do: a pool's objects constructed and destroyed in
their slots.
*/
static
void
test_object_lifetime()
{
    DPool<counted> p;

    live_things = 0;

    {
        counted* objects[32];

        for (int i = 0; i < 32; ++i)
        {
            objects[i] = p.create(i);
            D_TESTS_CHECK(objects[i] != nullptr);
        }

        D_TESTS_CHECK(live_things == 32);

        for (int i = 0; i < 32; ++i)
        {
            D_TESTS_CHECK(objects[i]->value == i);
        }

        /* destroy() runs the destructor BEFORE recycling the slot; the C
           kernel cannot, because it does not know a slot holds an object */
        for (int i = 0; i < 32; ++i)
        {
            D_TESTS_CHECK(p.destroy(objects[i]) == D_MEM_OK);
        }

        D_TESTS_CHECK(live_things == 0);
        D_TESTS_CHECK(p.size() == 0);
    }

    /*   release_slot on the raw face deliberately does NOT destruct, and the
     * count proves the difference is real rather than notional. */
    live_things = 0;
    {
        counted* leaked = p.create(1);

        D_TESTS_CHECK(live_things == 1);
        D_TESTS_CHECK(p.release_slot(static_cast<void*>(leaked)) == D_MEM_OK);
        /* raw release skipped the destructor */
        D_TESTS_CHECK(live_things == 1);

        live_things = 0;
    }

    return;
}

/* ------------------------------------------------------------------------ */
/*  5.  handles survive what pointers do not                                */
/* ------------------------------------------------------------------------ */
/*
test_handles
  A handle tells of a slot that a pointer would not.
*/
static
void
test_handles()
{
#if (D_INTERNAL_POOL_GENERATIONAL == 1)
    DPool<thing, D_POOL_POLICY_GENERATIONAL> p;

    DPool<thing, D_POOL_POLICY_GENERATIONAL>::handle_type h =
        p.create_handle(42u);

    D_TESTS_CHECK(!h.is_null());
    D_TESTS_CHECK(p.is_live(h));

    thing* t = p.resolve(h);
    D_TESTS_CHECK(t != nullptr);

    if (t)
    {
        D_TESTS_CHECK(t->tag == 42u);
    }

    D_TESTS_CHECK(p.destroy_handle(h) == D_MEM_OK);
    D_TESTS_CHECK(!p.is_live(h));
    D_TESTS_CHECK(p.resolve(h) == nullptr);

    /* the slot comes back under a new handle, at the same address */
    DPool<thing, D_POOL_POLICY_GENERATIONAL>::handle_type h2 =
        p.create_handle(7u);

    D_TESTS_CHECK(p.resolve(h2) == t);
    D_TESTS_CHECK(p.resolve(h) == nullptr);
    D_TESTS_CHECK(h != h2);

    /* destroying a spent handle is reported, not double-destroyed */
    D_TESTS_CHECK(p.destroy_handle(h) == D_MEM_ERR_STALE);

    /* a default-constructed handle is null and never resolves */
    DPool<thing, D_POOL_POLICY_GENERATIONAL>::handle_type fresh;
    D_TESTS_CHECK(fresh.is_null());
    D_TESTS_CHECK(p.resolve(fresh) == nullptr);
#else
    ++skipped;
#endif

    return;
}

/* ------------------------------------------------------------------------ */
/*  6.  the scope guard rewinds on every path                               */
/* ------------------------------------------------------------------------ */
/*
test_arena_scope
  A scope guard rewinds its arena on every path, unless dismissed.
*/
static
void
test_arena_scope()
{
#if (D_INTERNAL_ARENA_MARKS == 1)
    DArena    a;
    DMemSize before;
    void*    first = NULL;

    first  = a.allocate(64, 8);
    before = a.used();

    D_TESTS_CHECK(first != nullptr);

    {
        DArenaScope guard(a);

        a.allocate(4096, 16);
        a.allocate(4096, 16);
        D_TESTS_CHECK(a.used() > before);
    }

    D_TESTS_CHECK(a.used() == before);

    /* nesting */
    {
        DArenaScope outer(a);
        a.allocate(128, 8);

        {
            DArenaScope inner(a);
            a.allocate(256, 8);
        }

        D_TESTS_CHECK(a.used() > before);
    }

    D_TESTS_CHECK(a.used() == before);

    /* dismiss keeps the allocations */
    {
        DArenaScope guard(a);
        a.allocate(512, 8);
        guard.dismiss();
    }

    D_TESTS_CHECK(a.used() > before);
#else
    ++skipped;
#endif

    return;
}

/* ------------------------------------------------------------------------ */
/*  7.  standard containers over the adapters                               */
/* ------------------------------------------------------------------------ */
/*
test_allocators
  Standard containers over the adapters.
*/
static
void
test_allocators()
{
    /* a node-based container over a pool: one block per many nodes */
    {
        using list_t = std::list<int, DPoolAllocator<int>>;

        DNodePool nodes(d_mem_source_default(), 64);
        list_t    items((DPoolAllocator<int>(nodes)));

        /* the nodes an empty list holds are its library's affair: none in
           libstdc++ and libc++, a sentinel in MSVC's */
        const ::dj_pool_index own = nodes.size();

        for (int i = 0; i < 500; ++i)
        {
            items.push_back(i);
        }

        D_TESTS_CHECK(items.size() == 500);
        D_TESTS_CHECK(nodes.is_configured());
        /* every node came from the pool */
        D_TESTS_CHECK(nodes.size() == own + 500);
        D_TESTS_CHECK(nodes.slot_size() >= sizeof(int) + sizeof(void*) * 2);
        D_TESTS_CHECK(nodes.block_count() <= 9);   /* 500 nodes, 64 per block */

        int expect = 0;

        for (list_t::const_iterator it = items.begin();
             it != items.end();
             ++it)
        {
            D_TESTS_CHECK(*it == expect);
            ++expect;
        }

        /* erasing returns slots, and refilling reuses them without growing */
        DMemSize blocks = nodes.block_count();

        items.clear();
        D_TESTS_CHECK(nodes.size() == own);

        for (int i = 0; i < 500; ++i)
        {
            items.push_back(i);
        }

        D_TESTS_CHECK(nodes.block_count() == blocks);
    }

    /* a vector over an arena: allocations never come back individually */
    {
        DArena                             a;
        std::vector<int, DArenaAllocator<int>> v((DArenaAllocator<int>(a)));

        v.reserve(1000);

        for (int i = 0; i < 1000; ++i)
        {
            v.push_back(i);
        }

        D_TESTS_CHECK(v.size() == 1000);
        D_TESTS_CHECK(v[999] == 999);
        D_TESTS_CHECK(a.used() >= (1000 * sizeof(int)));

#if (D_INTERNAL_ARENA_OWNS == 1)
        D_TESTS_CHECK(a.owns(&v[0]));
#endif
    }

    /* a map, to prove rebinding to an unnameable node type works */
    {
        using map_t = std::map<int, int, std::less<int>,
                               DPoolAllocator<std::pair<const int, int>>>;

        DNodePool nodes(d_mem_source_default(), 32);
        map_t     m((std::less<int>()),
                    DPoolAllocator<std::pair<const int, int>>(nodes));

        const ::dj_pool_index own = nodes.size();

        for (int i = 0; i < 200; ++i)
        {
            m[i] = i * 2;
        }

        D_TESTS_CHECK(m.size() == 200);
        D_TESTS_CHECK(m[150] == 300);
        D_TESTS_CHECK(nodes.size() == own + 200);
    }

    return;
}

/* ------------------------------------------------------------------------ */
/*  8.  composition: a pool carved out of an arena over a static array      */
/* ------------------------------------------------------------------------ */
/*
test_composition
  A pool carved out of an arena over a static array.
*/
static
void
test_composition()
{
#if (D_INTERNAL_ARENA_AS_SOURCE == 1)
    static char storage[131072];

    DArena       backing(storage, static_cast<DMemSize>(sizeof(storage)));
    DPool<thing> p(backing.as_source(), 32);

    for (int i = 0; i < 200; ++i)
    {
        thing* t = p.create(static_cast<unsigned>(i));

        D_TESTS_CHECK(t != nullptr);

        if (t)
        {
            D_TESTS_CHECK(t->tag == static_cast<unsigned>(i));
#if (D_INTERNAL_ARENA_OWNS == 1)
            /* every byte from the static array */
            D_TESTS_CHECK(backing.owns(t));
#endif
        }
    }

    D_TESTS_CHECK(p.size() == 200);
    D_TESTS_CHECK(backing.used() > 0);
#else
    ++skipped;
#endif

    return;
}

/* ------------------------------------------------------------------------ */
/*  9.  move semantics do not disturb the kernel's invariants               */
/* ------------------------------------------------------------------------ */
/*
test_moves
  A move leaves the kernel's invariants as they were, and the moved-from
wrapper empty.
*/
static
void
test_moves()
{
    DArena a;
    void* p = a.allocate(256, 16);

    D_TESTS_CHECK(p != nullptr);
    std::memset(p, 0x3C, 256);

    DArena moved(std::move(a));

    D_TESTS_CHECK(static_cast<unsigned char*>(p)[0]   == 0x3C);
    D_TESTS_CHECK(static_cast<unsigned char*>(p)[255] == 0x3C);
#if (D_INTERNAL_ARENA_OWNS == 1)
    D_TESTS_CHECK(moved.owns(p));
    D_TESTS_CHECK(!a.owns(p));       /* the moved-from arena kept nothing */
#endif
    D_TESTS_CHECK(a.capacity() == 0);

    DPool<thing> tp;
    thing*      t = tp.create(9u);

    D_TESTS_CHECK(t != nullptr);

    DPool<thing> tp2(std::move(tp));

    D_TESTS_CHECK(t->tag == 9u);
    D_TESTS_CHECK(tp2.size() == 1);
    D_TESTS_CHECK(tp.capacity() == 0);

    return;
}

/*
heap_available
  Reports whether this configuration's default source can vend anything. The
MINIMAL preset compiles no system source at all, and the sections that
construct a default-source allocator have nothing to run against there.
*/
static
bool
heap_available()
{
    DMemorySource s = DMemorySource::default_source();
    void*         p = s.allocate(64, 0);

    if (!p)
    {
        return false;
    }

    s.release(p, 64, 0);

    return true;
}

/*
main
  Every section this build and its heap can run; 1 when a check failed.
*/
int
main()
{
    const bool heap = heap_available();

    std::printf("c++ parity harness: heap=%s stats=%d redzone=%d "
                "generational=%d size_bits=%d\n",
                heap ? "yes" : "no",
                static_cast<int>(D_INTERNAL_MEM_STATS),
                static_cast<int>(D_INTERNAL_MEM_REDZONE),
                static_cast<int>(D_INTERNAL_POOL_GENERATIONAL),
                static_cast<int>(D_INTERNAL_MEM_SIZE_BITS));

    /* these two need no heap in any configuration */
    test_arena_parity();
    test_composition();

    if (heap)
    {
        test_cost_law();
        test_pool_geometry_parity();
        test_object_lifetime();
        test_handles();
        test_arena_scope();
        test_allocators();
        test_moves();
    }
    else
    {
        std::printf("c++ parity harness: no heap in this configuration; "
                    "heap sections skipped\n");
        skipped += 7;
    }

    std::printf("c++ parity harness: %d section(s) skipped by configuration\n",
                skipped);
    std::printf(fails ? "CPP: %d FAILURE(S)\n" : "CPP: all checks passed\n",
                fails);

    return fails ? 1 : 0;
}


#endif  // floor, for now
