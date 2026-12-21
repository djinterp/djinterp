/*******************************************************************************
* djinterp [sync]                                          rcu_tests_threads.cpp
*
*   Section VII of the rcu.hpp suite: DRcuProtected's per-thread slots. Each
* thread that reads holds its own slot from its first read until it exits, its
* reads nest, the registry grows past its first chunk, and a thread that can't
* get a slot because memory has run out reads under the overflow count.
*   The values read are stamped nodes: a node a reader can still see that has
* been freed fails its stamp, and under AddressSanitizer fails louder. The
* section runs clean under AddressSanitizer and ThreadSanitizer.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/sync/rcu_tests_threads.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.22
*                                                            revised: 2026.12.21
*******************************************************************************/

// std
#include <vector>
// djinterp
#include "rcu_tests.hpp"


NS_DJINTERP
NS_TESTING

namespace
{

// threads_node_
//   struct: a value whose stamp a destructor clears, so a read of a freed one
// shows.
struct threads_node_
{
    static D_CONSTEXPR std::uint64_t live = 0x5EEDC0DEF00DFACEull;

    std::uint64_t stamp;
    int           value;

    explicit threads_node_(int _value = 0)
        : stamp(live)
        , value(_value)
    {}

    threads_node_(const threads_node_& _other)
        : stamp(live)
        , value(_other.value)
    {}

    ~threads_node_()
    {
        stamp = 0;
    }
};

typedef DRcuProtected<threads_node_> threads_value_;

// threads_wait_
//   function: waits until _flag is true, or the deadline passes.
bool threads_wait_(
    const std::atomic<bool>& _flag
)
{
    return spin_until(_flag, k_deadline_ms);
}

}   // namespace

/*
tests_threads_two_readers_and_a_writer_run_clean
  two threads read while a third writes.
  Tests the following:
  - two reader threads each take read_lock() in a loop and check the stamp of
    the node they read, while the main thread publishes 2,000 new nodes
  - no stamp ever fails; and, the old single slot gone, no read is unprotected
    (a use-after-free here was three runs in three under AddressSanitizer)
*/
bool tests_threads_two_readers_and_a_writer_run_clean()
{
    threads_value_           value(threads_node_(0), 2);
    std::atomic<bool>        stop(false);
    std::atomic<int>         failures(0);
    std::vector<std::thread> readers;

    for (int r = 0; r < 2; ++r)
    {
        readers.push_back(std::thread(
            [&value, &stop, &failures]()
            {
                while (!stop.load())
                {
                    threads_value_::DRcuReadGuard guard = value.read_lock();
                    const threads_node_&          node  = value.read(guard);

                    if (node.stamp != threads_node_::live)
                    {
                        failures.fetch_add(1);
                    }
                }
            }));
    }

    for (int i = 1; i <= 2000; ++i)
    {
        value.update(threads_node_(i));
    }

    stop.store(true);
    for (std::size_t i = 0; i < readers.size(); ++i)
    {
        readers[i].join();
    }

    return (failures.load() == 0);
}

/*
tests_threads_nested_reads_hold_the_outer_value
  an inner read that ends leaves the outer read open.
  Tests the following:
  - a thread takes an outer guard and reads a node, then takes and drops an
    inner guard
  - the writer then publishes four nodes; the scans they trigger free nothing,
    and the outer node's stamp holds
  - once the outer guard ends, the next scan frees everything retired
*/
bool tests_threads_nested_reads_hold_the_outer_value()
{
    // a first chunk of one slot: a scan at every second retire
    threads_value_ value(threads_node_(1), 1);
    bool           held  = false;
    bool           stamp = false;

    {
        threads_value_::DRcuReadGuard outer = value.read_lock();
        const threads_node_&          node  = value.read(outer);

        {
            threads_value_::DRcuReadGuard inner = value.read_lock();
            (void)value.read(inner);
        }

        for (int i = 2; i <= 5; ++i)
        {
            value.update(threads_node_(i));
        }

        held  = (value.pending_reclamation() == 4);
        stamp = ( (node.stamp == threads_node_::live) && (node.value == 1) );
    }

    value.update(threads_node_(6));

    return (held && stamp && (value.pending_reclamation() == 0));
}

/*
tests_threads_more_readers_than_the_first_chunk
  the registry grows to hold every reading thread at once.
  Tests the following:
  - on a value whose first chunk holds 2 slots, 8 threads each take a guard
    and hold it until all 8 are reading at once
  - every one gets a slot of its own (no read overflows), and reader_capacity()
    is then at least 8
  - the writer's updates meanwhile free nothing any of them can see
*/
bool tests_threads_more_readers_than_the_first_chunk()
{
    const int                readers = 8;
    threads_value_           value(threads_node_(0), 2);
    std::atomic<int>         reading(0);
    std::atomic<int>         overflowed(0);
    std::atomic<int>         failures(0);
    std::atomic<bool>        release(false);
    std::vector<std::thread> threads;

    for (int r = 0; r < readers; ++r)
    {
        threads.push_back(std::thread(
            [&]()
            {
                threads_value_::DRcuReadGuard guard = value.read_lock();
                const threads_node_&          node  = value.read(guard);

                if (guard.overflowed())
                {
                    overflowed.fetch_add(1);
                }

                reading.fetch_add(1);
                threads_wait_(release);

                if (node.stamp != threads_node_::live)
                {
                    failures.fetch_add(1);
                }
            }));
    }

    const bool all_at_once = spin_until_count(reading, readers,
                                              k_deadline_ms);

    for (int i = 1; i <= 16; ++i)
    {
        value.update(threads_node_(i));
    }

    release.store(true);
    for (std::size_t i = 0; i < threads.size(); ++i)
    {
        threads[i].join();
    }

    return ( all_at_once               &&
             (overflowed.load() == 0)  &&
             (failures.load() == 0)    &&
             (value.reader_capacity() >= static_cast<std::size_t>(readers)) );
}

/*
tests_threads_a_slot_is_released_when_its_thread_exits
  a thread that exits gives its slot back.
  Tests the following:
  - on a value whose first chunk holds 1 slot, five threads in turn each read
    once and exit
  - reader_capacity() is still 1: each took the slot the last one left
*/
bool tests_threads_a_slot_is_released_when_its_thread_exits()
{
    threads_value_ value(threads_node_(0), 1);

    for (int t = 0; t < 5; ++t)
    {
        std::thread reader(
            [&value]()
            {
                threads_value_::DRcuReadGuard guard = value.read_lock();
                (void)value.read(guard);
            });

        reader.join();
    }

    return (value.reader_capacity() == 1);
}

/*
tests_threads_overflow_reads_hold_back_reclamation
  a thread with no slot reads under the overflow count, safely.
  Tests the following:
  - on a value whose first chunk holds 1 slot, one thread takes it and holds
    a read; then, every new chunk failing as if memory had run out, a second
    thread's read finds no slot and overflows (its guard says so)
  - while the overflow read is open, the writer's updates free nothing it can
    see: its node's stamp holds
  - once both reads end, the next scan frees everything retired
*/
bool tests_threads_overflow_reads_hold_back_reclamation()
{
    threads_value_    value(threads_node_(0), 1);
    std::atomic<bool> first_reading(false);
    std::atomic<bool> second_reading(false);
    std::atomic<bool> release(false);
    std::atomic<bool> second_overflowed(false);
    std::atomic<bool> second_stamp(false);

    std::thread first(
        [&]()
        {
            threads_value_::DRcuReadGuard guard = value.read_lock();
            (void)value.read(guard);

            first_reading.store(true);
            threads_wait_(release);
        });

    threads_wait_(first_reading);
    DEpochRegistry::fail_next_chunks_for_testing(1000);

    std::thread second(
        [&]()
        {
            threads_value_::DRcuReadGuard guard = value.read_lock();
            const threads_node_&          node  = value.read(guard);

            second_overflowed.store(guard.overflowed());
            second_reading.store(true);
            threads_wait_(release);
            second_stamp.store(node.stamp == threads_node_::live);
        });

    threads_wait_(second_reading);

    for (int i = 1; i <= 6; ++i)
    {
        value.update(threads_node_(i));
    }

    const bool held = (value.pending_reclamation() == 6);

    release.store(true);
    first.join();
    second.join();
    DEpochRegistry::fail_next_chunks_for_testing(0);

    value.update(threads_node_(7));

    return ( second_overflowed.load()  &&
             second_stamp.load()       &&
             held                      &&
             (value.pending_reclamation() == 0) );
}

/*
tests_threads_a_read_after_overflow_takes_a_slot_again
  an overflowing thread tries for a slot on its next read.
  Tests the following:
  - as above, a thread's read overflows while every new chunk fails
  - once chunks can be made again, the same thread's next read takes a slot
    of its own (no overflow), and the registry has grown to 3 slots (1, then 2)
*/
bool tests_threads_a_read_after_overflow_takes_a_slot_again()
{
    threads_value_    value(threads_node_(0), 1);
    std::atomic<bool> first_reading(false);
    std::atomic<bool> release(false);
    bool              before = false;
    bool              after  = true;

    std::thread first(
        [&]()
        {
            threads_value_::DRcuReadGuard guard = value.read_lock();

            first_reading.store(true);
            threads_wait_(release);
        });

    threads_wait_(first_reading);

    std::thread second(
        [&]()
        {
            DEpochRegistry::fail_next_chunks_for_testing(1000);
            {
                threads_value_::DRcuReadGuard guard = value.read_lock();
                before = guard.overflowed();
            }

            DEpochRegistry::fail_next_chunks_for_testing(0);
            {
                threads_value_::DRcuReadGuard guard = value.read_lock();
                after = guard.overflowed();
            }
        });

    second.join();
    release.store(true);
    first.join();

    return ( before    &&
             (!after)  &&
             (value.reader_capacity() == 3) );
}

NS_END  // testing
NS_END  // djinterp
