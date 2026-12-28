/*******************************************************************************
* djinterp [re_std]                                                generator.hpp
*
* generator:
*   A function that gives one value after another with co_yield, as a range:
* each is made when it is asked for, and the function waits in between (C++23).
* The elements of another generator are given at once by co_yield
* elements_of(...), however deep they are in one another, and what one throws
* goes through all of them.
*
*   ITS MEMORY comes from an allocator: the one that the function is given after
* re_std::allocator_arg, or one that is made of nothing.
*
* HOW TO USE
* ----------
*   Include this header for re_std::generator and re_std::pmr::generator, part
* of re_std's <generator>; it needs C++20 or later:
*
*     re_std::generator<int> numbers()
*     {
*         for (int i = 0;; ++i) { co_yield i; }
*     }
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The language level config.hpp finds
* chooses what it declares.
*
*
* requires:  C++20 <--> C++26
* path:      /inc/re_std/cpp/generator/generator.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_GENERATOR_HPP
#define RE_STD_GENERATOR_HPP 1

// re_std
#include "../../config.hpp"                   // RE_STD_* configuration
#include "../coroutine/coroutine_traits.hpp"  // RE_STD_HAS_COROUTINE

#if ( (RE_STD_LANG_IS_CPP20_OR_HIGHER) && (RE_STD_HAS_COROUTINE) )

// std
#include <cstddef>  // size_t, ptrdiff_t
#include <cstring>  // memcpy
#include <new>      // placement new
// re_std
#include "../coroutine/coroutine_handle.hpp"  // coroutine_handle
#include "../coroutine/noop_coroutine.hpp"    // noop_coroutine
#include "../coroutine/suspend_always.hpp"    // suspend_always
#include "../cstddef/byte.hpp"                // byte
#include "../exception/exception_ptr.hpp"     // exception_ptr
#include "../iterator/default_sentinel.hpp"   // default_sentinel_t
#include "../iterator/std_iterator_tags.hpp"  // the tags that std knows
#include "../memory/addressof.hpp"            // addressof
#include "../memory/allocator.hpp"            // allocator
#include "../memory/allocator_arg.hpp"        // allocator_arg
#include "../memory/allocator_traits.hpp"     // allocator_traits
#include "../memory_resource/polymorphic_allocator.hpp"  // pmr's allocator
#include "../ranges/elements_of.hpp"          // elements_of
#include "../type_traits/type_traits.hpp"     // conditional, enable_if, is_...
#include "../utility/exchange.hpp"            // exchange
#include "../utility/move.hpp"                // move
#include "../ranges/iterator_t.hpp"           // iterator_t
#include "../ranges/range_checks.hpp"         // is_range and its kin
#include "../ranges/range_reference_t.hpp"    // range_reference_t
#include "../ranges/ranges_access.hpp"        // ranges::begin, end, size
#include "../ranges/sentinel_t.hpp"           // sentinel_t
#include "../ranges/view_interface.hpp"       // view_interface


namespace re_std
{

template<typename Ref,
         typename Value,
         typename Allocator>
class generator;  // below

namespace internal
{

    // generator_types
    //   trait: the types that a generator gives, by its first two parameters.
    template<typename Ref,
             typename Value>
    struct generator_types
    {
        // value_type, reference, yielded
        //   type: that of an element by itself, what its iterator gives, and
        // what a co_yield takes.
        typedef typename conditional<
            is_void<Value>::value,
            typename remove_cvref<Ref>::type,
            Value>::type value_type;
        typedef typename conditional<is_void<Value>::value,
                                     Ref&&,
                                     Ref>::type reference;
        typedef typename conditional<
            is_reference<reference>::value,
            reference,
            const reference&>::type yielded;
    };

    // frame_block
    //   struct: what the memory of a coroutine is asked for in: aligned as
    // operator new gives it.
    struct alignas(__STDCPP_DEFAULT_NEW_ALIGNMENT__) frame_block
    {
        unsigned char m_bytes[__STDCPP_DEFAULT_NEW_ALIGNMENT__];
    };

    /**
     * @brief Says how many blocks some bytes take.
     *
     * @param[in] _size  how many bytes.
     * @return how many blocks.
     */
    RE_STD_CONSTEXPR_INLINE
    std::size_t
    frame_blocks(
        std::size_t _size
    ) RE_STD_NOEXCEPT
    {
        return ( (_size + sizeof(frame_block) - 1) / sizeof(frame_block) );
    }

    // frame_allocator_of
    //   trait: an allocator of blocks, of any one.
    template<typename Allocator>
    using frame_allocator_of =
        typename allocator_traits<Allocator>::template rebind_alloc<
            frame_block>;

    // generator_frame
    //   class: what a generator's promise gets its coroutine's memory from: an
    // Allocator, which is kept after the coroutine where another one could not
    // give the memory back.
    template<typename Allocator>
    class generator_frame
    {
        // blocks, traits
        //   type: the allocator of blocks, and what is asked of it.
        typedef frame_allocator_of<Allocator> blocks;
        typedef allocator_traits<blocks>      traits;

        static_assert(is_pointer<typename traits::pointer>::value,
            "re_std::generator: its allocator gives pointers");
        static_assert((alignof(blocks) <= alignof(frame_block)),
            "re_std::generator: its allocator is not more aligned than what "
            "operator new gives");

        // is_kept
        //   constant: whether the allocator is kept.
        static constexpr bool is_kept =
            ( (!is_default_constructible<blocks>::value) ||
              (!traits::is_always_equal::value) );

    public:
        /**
         * @brief Gets the memory from an allocator that is made of nothing.
         *
         * @param[in] _size  how many bytes.
         * @return the memory.
         */
        static void*
        operator new(
            std::size_t _size
        )
        requires (is_default_constructible<Allocator>::value)
        {
            return make(_size, blocks(Allocator()));
        }

        /**
         * @brief Gets the memory from the allocator that the function was given
         *        after allocator_arg.
         *
         * @param[in] _size       how many bytes.
         * @param[in] _allocator  the allocator.
         * @return the memory.
         */
        template<typename    Given,
                 typename... Args>
        static void*
        operator new(
            std::size_t  _size,
            allocator_arg_t,
            const Given& _allocator,
            const Args&...
        )
        requires (is_convertible<const Given&, Allocator>::value)
        {
            return make(_size, blocks(static_cast<Allocator>(_allocator)));
        }

        /**
         * @brief The same, where the function is a member of an object.
         *
         * @param[in] _size       how many bytes.
         * @param[in] _allocator  the allocator.
         * @return the memory.
         */
        template<typename    This,
                 typename    Given,
                 typename... Args>
        static void*
        operator new(
            std::size_t  _size,
            const This&,
            allocator_arg_t,
            const Given& _allocator,
            const Args&...
        )
        requires (is_convertible<const Given&, Allocator>::value)
        {
            return make(_size, blocks(static_cast<Allocator>(_allocator)));
        }

        /**
         * @brief Gives the memory back.
         *
         * @param[in] _frame  the memory.
         * @param[in] _size   how many bytes were asked for.
         */
        static void
        operator delete(
            void*       _frame,
            std::size_t _size
        ) RE_STD_NOEXCEPT
        {
            const std::size_t own = frame_blocks(_size);

            if constexpr (is_kept)
            {
                blocks* kept = reinterpret_cast<blocks*>(
                    static_cast<frame_block*>(_frame) + own);
                blocks  all(re_std::move(*kept));

                kept->~blocks();
                traits::deallocate(all,
                                   static_cast<frame_block*>(_frame),
                                   own + frame_blocks(sizeof(blocks)));
            }
            else
            {
                blocks all;

                traits::deallocate(all, static_cast<frame_block*>(_frame), own);
            }

            return;
        }

    private:
        /**
         * @brief Gets it, and keeps the allocator after it.
         *
         * @param[in] _size       how many bytes.
         * @param[in] _allocator  the allocator.
         * @return the memory.
         */
        static void*
        make(
            std::size_t _size,
            blocks      _allocator
        )
        {
            const std::size_t own = frame_blocks(_size);

            if constexpr (is_kept)
            {
                frame_block* frame = traits::allocate(
                    _allocator, own + frame_blocks(sizeof(blocks)));

                ::new (static_cast<void*>(frame + own))
                    blocks(re_std::move(_allocator));

                return frame;
            }
            else
            {
                return traits::allocate(_allocator, own);
            }
        }
    };

    // generator_frame<void>
    //   class: that of a generator that does not say which allocator it is made
    // with: any one, with a function after the coroutine that gives the memory
    // back.
    template<>
    class generator_frame<void>
    {
        // gives_back
        //   type: that function.
        typedef void (*gives_back)(void*, std::size_t) noexcept;

        // kept_after
        //   struct: what comes after the coroutine: the function, and the
        // allocator where another one could not give the memory back.
        template<typename Blocks,
                 bool     IsKept>
        struct kept_after
        {
            gives_back m_gives_back;
            Blocks     m_allocator;
        };

        template<typename Blocks>
        struct kept_after<Blocks, false>
        {
            gives_back m_gives_back;
        };

        // is_kept
        //   constant: whether an allocator is kept.
        template<typename Blocks>
        static constexpr bool is_kept =
            ( (!is_default_constructible<Blocks>::value) ||
              (!allocator_traits<Blocks>::is_always_equal::value) );

    public:
        /**
         * @brief Gets the memory from an allocator.
         *
         * @param[in] _size  how many bytes.
         * @return the memory.
         */
        static void*
        operator new(
            std::size_t _size
        )
        {
            return make(_size, frame_allocator_of<allocator<byte> >());
        }

        /**
         * @brief Gets the memory from the allocator that the function was given
         *        after allocator_arg.
         *
         * @param[in] _size       how many bytes.
         * @param[in] _allocator  the allocator.
         * @return the memory.
         */
        template<typename    Given,
                 typename... Args>
        static void*
        operator new(
            std::size_t  _size,
            allocator_arg_t,
            const Given& _allocator,
            const Args&...
        )
        {
            return make(_size, frame_allocator_of<Given>(_allocator));
        }

        /**
         * @brief The same, where the function is a member of an object.
         *
         * @param[in] _size       how many bytes.
         * @param[in] _allocator  the allocator.
         * @return the memory.
         */
        template<typename    This,
                 typename    Given,
                 typename... Args>
        static void*
        operator new(
            std::size_t  _size,
            const This&,
            allocator_arg_t,
            const Given& _allocator,
            const Args&...
        )
        {
            return make(_size, frame_allocator_of<Given>(_allocator));
        }

        /**
         * @brief Gives the memory back, by the function after it.
         *
         * @param[in] _frame  the memory.
         * @param[in] _size   how many bytes were asked for.
         */
        static void
        operator delete(
            void*       _frame,
            std::size_t _size
        ) RE_STD_NOEXCEPT
        {
            gives_back how;

            std::memcpy(&how,
                        static_cast<frame_block*>(_frame) + frame_blocks(_size),
                        sizeof(how));
            how(_frame, _size);

            return;
        }

    private:
        /**
         * @brief Gets it, and puts the function after it.
         *
         * @param[in] _size       how many bytes.
         * @param[in] _allocator  the allocator.
         * @return the memory.
         */
        template<typename Blocks>
        static void*
        make(
            std::size_t _size,
            Blocks      _allocator
        )
        {
            typedef kept_after<Blocks, is_kept<Blocks> > after;

            static_assert(
                is_pointer<typename allocator_traits<Blocks>::pointer>::value,
                "re_std::generator: its allocator gives pointers");
            static_assert((alignof(after) <= alignof(frame_block)),
                "re_std::generator: its allocator is not more aligned than "
                "what operator new gives");

            const std::size_t own   = frame_blocks(_size);
            frame_block*      frame = allocator_traits<Blocks>::allocate(
                _allocator, own + frame_blocks(sizeof(after)));

            if constexpr (is_kept<Blocks>)
            {
                ::new (static_cast<void*>(frame + own))
                    after{ &give_back<Blocks>, re_std::move(_allocator) };
            }
            else
            {
                ::new (static_cast<void*>(frame + own))
                    after{ &give_back<Blocks> };
            }

            return frame;
        }

        /**
         * @brief Gives it back to an allocator of the type that it was got
         *        from.
         *
         * @param[in] _frame  the memory.
         * @param[in] _size   how many bytes were asked for.
         */
        template<typename Blocks>
        static void
        give_back(
            void*       _frame,
            std::size_t _size
        ) RE_STD_NOEXCEPT
        {
            typedef kept_after<Blocks, is_kept<Blocks> > after;

            const std::size_t own = frame_blocks(_size);
            after* const      kept = reinterpret_cast<after*>(
                static_cast<frame_block*>(_frame) + own);

            if constexpr (is_kept<Blocks>)
            {
                Blocks all(re_std::move(kept->m_allocator));

                kept->~after();
                allocator_traits<Blocks>::deallocate(
                    all,
                    static_cast<frame_block*>(_frame),
                    own + frame_blocks(sizeof(after)));
            }
            else
            {
                Blocks all;

                kept->~after();
                allocator_traits<Blocks>::deallocate(
                    all,
                    static_cast<frame_block*>(_frame),
                    own + frame_blocks(sizeof(after)));
            }

            return;
        }
    };

    // generator_error
    //   class: what one generator has thrown, for the one around it.
    class generator_error
    {
    public:
        /**
         * @brief Keeps the exception that is handled.
         */
        void
        take() RE_STD_NOEXCEPT
        {
#if RE_STD_HAS_EXCEPTIONS
                m_error = re_std::current_exception();
#endif

            return;
        }

        /**
         * @brief Throws it here, where there is one.
         */
        void
        give()
        {
#if RE_STD_HAS_EXCEPTIONS
                if (m_error)
                {
                    re_std::rethrow_exception(re_std::move(m_error));
                }
#endif

            return;
        }

#if RE_STD_HAS_EXCEPTIONS

    private:
        exception_ptr m_error;

#endif
    };

    // generator_access
    //   struct: gives what is private to a generator and to its promise, to one
    // another.
    struct generator_access
    {
        /**
         * @brief Gives the coroutine of a generator.
         *
         * @param[in] _generator  the generator.
         * @return a reference to its handle.
         */
        template<typename Generator>
        static const typename Generator::handle&
        handle_of(
            const Generator& _generator
        ) RE_STD_NOEXCEPT
        {
            return _generator.m_handle;
        }

        /**
         * @brief Has a coroutine go on until the next element, or to its end.
         *
         * @param[in] _handle  the outermost.
         */
        template<typename Handle>
        static void
        next(
            const Handle& _handle
        )
        {
            _handle.promise().m_active.resume();

            return;
        }

        /**
         * @brief Has a coroutine begin.
         *
         * @param[in] _handle  the coroutine.
         */
        template<typename Handle>
        static void
        start(
            const Handle& _handle
        )
        {
            _handle.promise().m_active = _handle;
            _handle.resume();

            return;
        }

        /**
         * @brief Gives what was yielded last.
         *
         * @param[in] _handle  the outermost.
         * @return a pointer to it.
         */
        template<typename Handle>
        static auto
        value_of(
            const Handle& _handle
        ) RE_STD_NOEXCEPT
        {
            return _handle.promise().m_value;
        }
    };

    // generator_promise
    //   class: what the promises of all generators have that yield the same
    // type. Of some in one another the outermost has what was yielded last, and
    // which one goes on.
    template<typename Yielded>
    class generator_promise
    {
    public:
        // pointer
        //   type: what a yielded object is remembered by.
        typedef typename add_pointer<Yielded>::type pointer;

        generator_promise() = default;

        generator_promise(const generator_promise&) = delete;

        generator_promise& operator=(const generator_promise&) = delete;

        /**
         * @brief Has the coroutine wait until it is asked for the first
         *        element.
         *
         * @return what it waits by.
         */
        suspend_always
        initial_suspend() const RE_STD_NOEXCEPT
        {
            return suspend_always();
        }

        // final_wait
        //   struct: what a coroutine that is through waits by: the one that
        // yielded its elements goes on, where there is one.
        struct final_wait
        {
            /**
             * @brief Says that it waits.
             *
             * @return false.
             */
            bool
            await_ready() const RE_STD_NOEXCEPT
            {
                return false;
            }

            /**
             * @brief Says which coroutine goes on.
             *
             * @param[in] _this  the one that is through.
             * @return the one around it, or none.
             */
            template<typename Promise>
            coroutine_handle<>
            await_suspend(
                coroutine_handle<Promise> _this
            ) const RE_STD_NOEXCEPT
            {
                generator_promise& ended = _this.promise();

                if (ended.m_root == &ended)
                {
                    return noop_coroutine();
                }

                ended.m_root->m_active = ended.m_outer;

                return ended.m_outer;
            }

            /**
             * @brief Does nothing: it does not go on.
             */
            void
            await_resume() const RE_STD_NOEXCEPT
            {
                return;
            }
        };

        /**
         * @brief Has the coroutine wait at its end.
         *
         * @return what it waits by.
         */
        final_wait
        final_suspend() const RE_STD_NOEXCEPT
        {
            return final_wait();
        }

        /**
         * @brief Gives an element, and waits.
         *
         * @param[in] _value  the element, which is there until it goes on.
         * @return what it waits by.
         */
        suspend_always
        yield_value(
            Yielded _value
        ) RE_STD_NOEXCEPT
        {
            m_root->m_value = re_std::addressof(_value);

            return suspend_always();
        }

        // copied_wait
        //   struct: what a coroutine waits by that gives a copy: it has that.
        struct copied_wait
        {
            // value_type
            //   type: that of the copy.
            typedef typename remove_cvref<Yielded>::type value_type;

            /**
             * @brief Copies an element.
             *
             * @param[in] _value  the element.
             * @param[in] _root   the promise that is told of it.
             */
            copied_wait(
                const value_type&  _value,
                generator_promise& _root
            )
                : m_value(_value),
                  m_root(_root)
            {}

            /**
             * @brief Says that it waits.
             *
             * @return false.
             */
            bool
            await_ready() const RE_STD_NOEXCEPT
            {
                return false;
            }

            /**
             * @brief Tells of the copy.
             */
            void
            await_suspend(
                coroutine_handle<>
            ) RE_STD_NOEXCEPT
            {
                m_root.m_value = re_std::addressof(m_value);

                return;
            }

            /**
             * @brief Goes on.
             */
            void
            await_resume() const RE_STD_NOEXCEPT
            {
                return;
            }

            value_type         m_value;
            generator_promise& m_root;
        };

        /**
         * @brief Gives a copy of an element, where the generator gives what is
         *        moved from and the element is not.
         *
         * @param[in] _value  the element.
         * @return what it waits by.
         */
        copied_wait
        yield_value(
            const typename remove_reference<Yielded>::type& _value
        )
        requires ((is_rvalue_reference<Yielded>::value) &&
                  (is_constructible<
                       typename remove_cvref<Yielded>::type,
                       const typename remove_reference<Yielded>::type&>::value))
        {
            return copied_wait(_value, *m_root);
        }

        // nested_wait
        //   struct: what a coroutine waits by that gives the elements of
        // another generator: it has that, and goes on when that is through.
        template<typename Inner>
        struct nested_wait
        {
            /**
             * @brief Keeps the generator.
             *
             * @param[in,out] _inner  the generator, which is moved from.
             */
            explicit nested_wait(
                Inner&& _inner
            ) RE_STD_NOEXCEPT
                : m_inner(re_std::move(_inner))
            {}

            /**
             * @brief Says whether there is nothing to go through.
             *
             * @return true if there is not.
             */
            bool
            await_ready() const RE_STD_NOEXCEPT
            {
                return !generator_access::handle_of(m_inner);
            }

            /**
             * @brief Has the other coroutine go on.
             *
             * @param[in] _outer  the one that waits.
             * @return the other.
             */
            template<typename Promise>
            coroutine_handle<>
            await_suspend(
                coroutine_handle<Promise> _outer
            ) RE_STD_NOEXCEPT
            {
                generator_promise& outer = _outer.promise();
                generator_promise& inner =
                    generator_access::handle_of(m_inner).promise();

                inner.m_root          = outer.m_root;
                inner.m_outer         = _outer;
                inner.m_error         = &m_error;
                inner.m_root->m_active = generator_access::handle_of(m_inner);

                return generator_access::handle_of(m_inner);
            }

            /**
             * @brief Goes on; what the other one has thrown is thrown here.
             */
            void
            await_resume()
            {
                m_error.give();

                return;
            }

            Inner           m_inner;
            generator_error m_error;
        };

        /**
         * @brief Gives each element of another generator that yields the same.
         *
         * @param[in] _elements  the generator, which is moved from.
         * @return what it waits by.
         */
        template<typename Ref,
                 typename Value,
                 typename Allocator,
                 typename Unused>
        nested_wait<generator<Ref, Value, Allocator> >
        yield_value(
            ranges::elements_of<generator<Ref, Value, Allocator>&&,
                                Unused> _elements
        ) RE_STD_NOEXCEPT
        requires (is_same<typename generator<Ref, Value, Allocator>::yielded,
                          Yielded>::value)
        {
            return nested_wait<generator<Ref, Value, Allocator> >(
                re_std::move(_elements.range));
        }

        /**
         * @brief The same of a generator that has a name: it is moved from,
         *        too.
         *
         * @param[in] _elements  the generator, which is moved from.
         * @return what it waits by.
         */
        template<typename Ref,
                 typename Value,
                 typename Allocator,
                 typename Unused>
        nested_wait<generator<Ref, Value, Allocator> >
        yield_value(
            ranges::elements_of<generator<Ref, Value, Allocator>&,
                                Unused> _elements
        ) RE_STD_NOEXCEPT
        requires (is_same<typename generator<Ref, Value, Allocator>::yielded,
                          Yielded>::value)
        {
            return nested_wait<generator<Ref, Value, Allocator> >(
                re_std::move(_elements.range));
        }

        /**
         * @brief Gives each element of a range, by a generator that goes
         *        through it.
         *
         * @param[in] _elements  the range.
         * @return what it waits by.
         */
        template<typename Range,
                 typename Allocator>
        auto
        yield_value(
            ranges::elements_of<Range, Allocator> _elements
        )
        requires ((is_input_range<Range>::value) &&
                  (is_convertible<ranges::range_reference_t<Range>,
                                  Yielded>::value))
        {
            typedef generator<Yielded, void, Allocator> through;

            return nested_wait<through>(
                go_through<Allocator,
                           ranges::iterator_t<Range>,
                           ranges::sentinel_t<Range> >(
                    allocator_arg,
                    _elements.allocator,
                    ranges::begin(_elements.range),
                    ranges::end(_elements.range)));
        }

        // a generator gives, and waits for nothing else
        void await_transform() = delete;

        /**
         * @brief Ends the coroutine.
         */
        void
        return_void() const RE_STD_NOEXCEPT
        {
            return;
        }

        /**
         * @brief Keeps what was thrown for the coroutine around this one;
         *        throws it on where there is none.
         */
        void
        unhandled_exception()
        {
            if (m_error != nullptr)
            {
                m_error->take();
            }
#if RE_STD_HAS_EXCEPTIONS
                else
                {
                    throw;
                }
#endif

            return;
        }

    private:
        friend struct generator_access;

#if ( defined(__GNUC__) && !defined(__clang__) && (__GNUC__ >= 11) )
    // GCC takes an operator new that is a template for one that the operator
    // delete beside it does not belong to
    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wmismatched-new-delete"
#endif

        /**
         * @brief Goes through a range.
         *
         * @param[in] _at   where to begin.
         * @param[in] _end  the end.
         * @return the generator.
         */
        template<typename Allocator,
                 typename Iter,
                 typename Sent>
        static generator<Yielded, void, Allocator>
        go_through(
            allocator_arg_t,
            Allocator,
            Iter _at,
            Sent _end
        )
        {
            for (; _at != _end; ++_at)
            {
                co_yield static_cast<Yielded>(*_at);
            }
        }

#if ( defined(__GNUC__) && !defined(__clang__) && (__GNUC__ >= 11) )
    #pragma GCC diagnostic pop
#endif

        // of the outermost: what was yielded last, and the one that goes on; of
        // each other: the outermost, the one around it, and where its exception
        // goes
        pointer            m_value  = nullptr;
        coroutine_handle<> m_active = nullptr;
        generator_promise* m_root   = this;
        coroutine_handle<> m_outer  = nullptr;
        generator_error*   m_error  = nullptr;
    };

}  // internal

// generator
//   class: a view of what a coroutine gives with co_yield, one element after
// the other, each made when it is asked for.
template<typename Ref,
         typename Value = void,
         typename Allocator = void>
class generator
    : public ranges::view_interface<generator<Ref, Value, Allocator> >
{
    // types
    //   type: what it gives.
    typedef internal::generator_types<Ref, Value> types;

    static_assert( ( (is_same<typename types::value_type,
                              typename remove_cvref<
                                  typename types::value_type>::type>::value) &&
                     (is_object<typename types::value_type>::value) ),
        "re_std::generator: its values are objects, neither const nor "
        "volatile");
    static_assert( ( (is_reference<typename types::reference>::value) ||
                     ( (is_object<typename types::reference>::value) &&
                       (is_copy_constructible<
                            typename types::reference>::value) ) ),
        "re_std::generator: it gives references, or objects that are copied");

    friend struct internal::generator_access;

    class iterator;

public:
    // yielded
    //   type: what a co_yield takes.
    typedef typename types::yielded yielded;

    // promise_type
    //   class: what the coroutine speaks to it by.
    class promise_type
        : public internal::generator_frame<Allocator>,
          public internal::generator_promise<yielded>
    {
    public:
        /**
         * @brief Gives the generator that the function returns.
         *
         * @return the generator.
         */
        generator
        get_return_object() RE_STD_NOEXCEPT
        {
            return generator(
                coroutine_handle<promise_type>::from_promise(*this));
        }
    };

    /**
     * @brief Takes the coroutine of another.
     *
     * @param[in,out] _other  the other one, which is left without.
     */
    generator(
        generator&& _other
    ) RE_STD_NOEXCEPT
        : m_handle(re_std::exchange(_other.m_handle, handle()))
    {}

    generator(const generator&) = delete;

    /**
     * @brief Ends the coroutine where it is.
     */
    ~generator()
    {
        if (m_handle)
        {
            m_handle.destroy();
        }
    }

    /**
     * @brief Takes the coroutine of another.
     *
     * @param[in] _other  the other one.
     * @return *this.
     */
    generator&
    operator=(
        generator _other
    ) RE_STD_NOEXCEPT
    {
        const handle own = m_handle;

        m_handle        = _other.m_handle;
        _other.m_handle = own;

        return *this;
    }

    /**
     * @brief Has the coroutine go on to its first element: once.
     *
     * @return an iterator to it.
     */
    iterator
    begin()
    {
        internal::generator_access::start(m_handle);

        return iterator(m_handle);
    }

    /**
     * @brief Gives the end: where the coroutine is through.
     *
     * @return what is reached there.
     */
    default_sentinel_t
    end() const RE_STD_NOEXCEPT
    {
        return default_sentinel_t();
    }

private:
    // handle
    //   type: what the coroutine is had by.
    typedef coroutine_handle<promise_type> handle;

    /**
     * @brief Makes one of a coroutine.
     *
     * @param[in] _handle  the coroutine, which waits at its begin.
     */
    explicit generator(
        handle _handle
    ) RE_STD_NOEXCEPT
        : m_handle(_handle)
    {}

    handle m_handle;
};

// generator::iterator
//   class: goes on with the coroutine: not to be copied.
template<typename Ref,
         typename Value,
         typename Allocator>
class generator<Ref, Value, Allocator>::iterator
{
    friend generator;

public:
    // iterator_concept, value_type, difference_type, reference
    //   type: it goes on once; the elements', and a distance that there is none
    // of.
    typedef internal::std_input_tag    iterator_concept;
    typedef typename types::value_type value_type;
    typedef std::ptrdiff_t             difference_type;
    typedef typename types::reference  reference;

    // one that is copied would go on for both
    iterator(const iterator&) = delete;

    /**
     * @brief Takes the place of another.
     *
     * @param[in,out] _other  the other one.
     */
    iterator(
        iterator&& _other
    ) RE_STD_NOEXCEPT
        : m_handle(re_std::exchange(_other.m_handle, handle()))
    {}

    iterator& operator=(const iterator&) = delete;

    /**
     * @brief Takes the place of another.
     *
     * @param[in,out] _other  the other one.
     * @return *this.
     */
    iterator&
    operator=(
        iterator&& _other
    ) RE_STD_NOEXCEPT
    {
        m_handle = re_std::exchange(_other.m_handle, handle());

        return *this;
    }

    /**
     * @brief Gives the element.
     *
     * @return what the coroutine gave.
     */
    reference
    operator*() const noexcept(is_nothrow_copy_constructible<reference>::value)
    {
        return static_cast<reference>(
            *internal::generator_access::value_of(m_handle));
    }

    /**
     * @brief Has the coroutine go on to the next element, or to its end.
     *
     * @return *this.
     */
    iterator&
    operator++()
    {
        internal::generator_access::next(m_handle);

        return *this;
    }

    /**
     * @brief Has the coroutine go on.
     */
    void
    operator++(
        int
    )
    {
        ++*this;

        return;
    }

    /**
     * @brief Says whether the coroutine is through.
     *
     * @param[in] _a  the iterator.
     * @return true if it is.
     */
    friend
    bool
    operator==(
        const iterator& _a,
        default_sentinel_t
    )
    {
        return _a.m_handle.done();
    }

private:
    /**
     * @brief Makes one of a coroutine.
     *
     * @param[in] _handle  the coroutine.
     */
    explicit iterator(
        handle _handle
    ) RE_STD_NOEXCEPT
        : m_handle(_handle)
    {}

    handle m_handle;
};

namespace pmr
{

    // generator
    //   type: one whose memory comes from a memory_resource.
    template<typename Ref,
             typename Value = void>
    using generator =
        re_std::generator<Ref, Value, polymorphic_allocator<> >;

}  // pmr

}  // re_std

#endif  // ( (RE_STD_LANG_IS_CPP20_OR_HIGHER) && (RE_STD_HAS_COROUTINE) )


#endif  // RE_STD_GENERATOR_HPP
