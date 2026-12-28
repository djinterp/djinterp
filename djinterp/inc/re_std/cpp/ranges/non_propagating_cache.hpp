/*******************************************************************************
* djinterp [re_std]                                    non_propagating_cache.hpp
*
* non_propagating_cache:
*   What a view remembers of its range: where that begins, or what an iterator
* gave. It holds for that view alone, and is not copied or moved with it.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <ranges> instead.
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
* requires:  C++11 <--> C++26
* path:      /inc/re_std/cpp/ranges/non_propagating_cache.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.12
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_NON_PROPAGATING_CACHE_HPP
#define RE_STD_RANGES_NON_PROPAGATING_CACHE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../iterator/iter_reference_t.hpp"  // iter_reference_t
#include "../memory/addressof.hpp"           // addressof
#include "../memory/construct_at.hpp"        // construct_at
#include "../memory/destroy_at.hpp"          // destroy_at
#include "../optional/optional_base.hpp"     // optional_storage
#include "../utility/forward.hpp"            // forward
#include "../utility/made_by_call.hpp"       // made_by_call


namespace re_std
{

namespace internal
{

    // no_cache
    //   struct: what stands in its place where a view has nothing to remember.
    struct no_cache
    {};

    // non_propagating_cache
    //   class: room for a Type, which a copy of it does not take with it, and
    // which is given up by moving from it.
    template<typename Type>
    class non_propagating_cache
    {
    public:
        /**
         * @brief Makes an empty one.
         */
        RE_STD_CONSTEXPR
        non_propagating_cache() RE_STD_NOEXCEPT
            : m_room()
        {}

        /**
         * @brief Makes an empty one, whatever the other has.
         */
        RE_STD_CONSTEXPR
        non_propagating_cache(
            const non_propagating_cache&
        ) RE_STD_NOEXCEPT
            : m_room()
        {}

        /**
         * @brief Makes an empty one, and empties the other.
         *
         * @param[in,out] _other  the other one.
         */
        RE_STD_CONSTEXPR_CPP20
        non_propagating_cache(
            non_propagating_cache&& _other
        ) RE_STD_NOEXCEPT
            : m_room()
        {
            _other.reset();
        }

        /**
         * @brief Empties this one, whatever the other has.
         *
         * @param[in] _other  the other one.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP20
        non_propagating_cache&
        operator=(
            const non_propagating_cache& _other
        ) RE_STD_NOEXCEPT
        {
            if (this != re_std::addressof(_other))
            {
                reset();
            }

            return *this;
        }

        /**
         * @brief Empties both.
         *
         * @param[in,out] _other  the other one.
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP20
        non_propagating_cache&
        operator=(
            non_propagating_cache&& _other
        ) RE_STD_NOEXCEPT
        {
            reset();
            _other.reset();

            return *this;
        }

        /**
         * @brief Says whether there is something in it.
         *
         * @return true if there is.
         */
        RE_STD_CONSTEXPR
        bool
        has_value() const RE_STD_NOEXCEPT
        {
            return m_room.m_engaged;
        }

        /**
         * @brief Gives what is in it.
         *
         * @return a reference to it.
         */
        RE_STD_CONSTEXPR_CPP14
        Type&
        operator*() RE_STD_NOEXCEPT
        {
            return m_room.m_value;
        }

        /**
         * @brief Gives what is in a const one.
         *
         * @return a reference to it.
         */
        RE_STD_CONSTEXPR
        const Type&
        operator*() const RE_STD_NOEXCEPT
        {
            return m_room.m_value;
        }

        /**
         * @brief Puts something in it.
         *
         * @param[in] _args  what it is made of, forwarded.
         * @return a reference to it.
         */
        template<typename... Args>
        RE_STD_CONSTEXPR_CPP20
        Type&
        emplace(
            Args&&... _args
        )
        {
            reset();
            m_room.construct(re_std::forward<Args>(_args)...);

            return m_room.m_value;
        }

        /**
         * @brief Puts what an iterator gives in it: from C++17 on it is made
         *        there, and neither copied nor moved.
         *
         * @param[in] _at  the iterator.
         * @return a reference to it.
         */
        template<typename Iter>
        RE_STD_CONSTEXPR_CPP20
        Type&
        emplace_deref(
            const Iter& _at
        )
        {
            re_std::destroy_at(re_std::addressof(m_room));

            emptied empty_if_thrown(m_room);

            re_std::construct_at(re_std::addressof(m_room),
                                 made_by_call(),
                                 dereference(),
                                 _at);
            empty_if_thrown.release();

            return m_room.m_value;
        }

        /**
         * @brief Empties it.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        reset() RE_STD_NOEXCEPT
        {
            m_room.destroy();

            return;
        }

    private:
        // room
        //   type: a value or none, as an optional has it.
        typedef optional_storage<Type> room;

        // dereference
        //   struct: gives what an iterator gives.
        struct dereference
        {
            /**
             * @brief Gives it.
             *
             * @param[in] _at  the iterator.
             * @return what it gives.
             */
            template<typename Iter>
            RE_STD_CONSTEXPR
            iter_reference_t<Iter>
            operator()(
                const Iter& _at
            ) const
            {
                return *_at;
            }
        };

        // emptied
        //   class: makes an empty room where one was given up, and nothing was
        // made in its place.
        class emptied
        {
        public:
            /**
             * @brief Remembers the room.
             *
             * @param[in,out] _room  the room.
             */
            RE_STD_CONSTEXPR_CPP20 explicit
            emptied(
                room& _room
            ) RE_STD_NOEXCEPT
                : m_room(re_std::addressof(_room))
            {}

            /**
             * @brief Makes an empty one, unless it was released.
             */
            RE_STD_CONSTEXPR_CPP20
            ~emptied()
            {
                if (m_room != nullptr)
                {
                    re_std::construct_at(m_room);
                }
            }

            /**
             * @brief Leaves the room as it is.
             */
            RE_STD_CONSTEXPR_CPP20
            void
            release() RE_STD_NOEXCEPT
            {
                m_room = nullptr;

                return;
            }

        private:
            room* m_room;
        };

        room m_room;
    };

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_NON_PROPAGATING_CACHE_HPP
