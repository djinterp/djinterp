/*******************************************************************************
* djinterp [container]                               linked_list_tests_model.cpp
*
* linked_list.hpp: random edits of a DLinkedList against std::list's.
*   Two lists and two std::lists are given the same edits, and after each are
* compared forward, backward, by their ends and by the links of their nodes.
* The elements own memory, count themselves and can be told to throw as they
* are copied, so that one ended twice, or never, shows. Every topology,
* arrangement of sentinels and storage a list may have is run in each of the
* three directions, and the three choices of ends take turns.
*   DListBase's algorithms and DSequentialBase's are among the edits.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/container/list/linked_list_tests_model.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.29
*******************************************************************************/
// std
#include <algorithm>   // std::rotate
#include <cstddef>     // std::size_t
#include <cstdio>      // std::printf
#include <functional>  // std::greater
#include <iterator>    // std::next, std::prev
#include <list>        // std::list, the model
#include <memory>      // std::unique_ptr
#include <random>      // std::mt19937
#include <stdexcept>   // std::length_error
#include <string>      // std::string, std::to_string
#include <utility>     // std::move, std::swap
// djinterp
#include "linked_list_tests.hpp"  // the suite's declarations
#include <djinterp/cpp/container/list/linked/linked_list.hpp>  // under test


NS_DJINTERP
NS_TESTING

namespace
{
    // DThrown
    //   fixture: what a DElement or a comparison throws when it is told to.
    struct DThrown
    {};

    // DElement
    //   fixture: a value and a tag that says which element it is, the value
    // alone being compared, so that equal elements can be told apart. It owns
    // an allocation, so that one ended twice, or never, shows; it counts
    // itself; and its copies can be told to throw.
    struct DElement
    {
        int                  value;
        int                  tag;
        std::unique_ptr<int> owned;

        static inline int alive    = 0;
        static inline int copies   = -1;  // copies left before one throws

        // DElement
        //   method: a zero with no tag.
        DElement()
            : DElement(0,
                       0)
        {}

        // DElement
        //   method: holds a copy of its value outside itself, so that a lost or
        // doubled element shows.
        DElement(
            int _value,
            int _tag
        )
            : value(_value),
              tag(_tag),
              owned(new int(_value))
        {
            ++alive;
        }

        // DElement
        //   method: throws when the copies allowed have run out.
        DElement(
            const DElement& _other
        )
            : value(_other.value),
              tag(_other.tag)
        {
            if (copies == 0)
            {
                throw DThrown();
            }

            copies -= (copies > 0) ? 1 : 0;
            owned.reset(new int(*_other.owned));
            ++alive;
        }

        // DElement
        //   method: leaves the source with a value no element has.
        DElement(
            DElement&& _other
        ) noexcept
            : value(_other.value),
              tag(_other.tag),
              owned(std::move(_other.owned))
        {
            _other.value = -1;
            ++alive;
        }

        // operator=
        //   method: copies what the other holds outside itself too.
        DElement& operator=(
            const DElement& _other
        )
        {
            value = _other.value;
            tag   = _other.tag;
            owned.reset(new int(*_other.owned));

            return *this;
        }

        // operator=
        //   method: takes what the other holds outside itself.
        DElement& operator=(
            DElement&& _other
        ) noexcept
        {
            value = _other.value;
            tag   = _other.tag;
            owned = std::move(_other.owned);

            return *this;
        }

        // ~DElement
        //   method: counts itself out.
        ~DElement()
        {
            --alive;
        }

        // operator==
        //   method: by value alone, the tag left out.
        bool operator==(
            const DElement& _other
        ) const
        {
            return (value == _other.value);
        }

        // operator<
        //   method: by value alone, so that a sort's stability shows in the
        // tags.
        bool operator<(
            const DElement& _other
        ) const
        {
            return (value < _other.value);
        }

        // operator>
        //   method: by value alone, the tag left out.
        bool operator>(
            const DElement& _other
        ) const
        {
            return (value > _other.value);
        }

        // same
        //   method: the same element, tag included, and whole.
        bool same(
            const DElement& _other
        ) const
        {
            return ( (value == _other.value)  &&
                     (tag == _other.tag)      &&
                     (owned != nullptr)       &&
                     (*owned == value) );
        }
    };

    // DRun
    //   class: two lists and two std::lists given the same random edits, and
    // compared after each. m_failed says what first went wrong, or is empty.
    template<typename List>
    class DRun
    {
    public:
        using model_type = std::list<DElement>;

        static constexpr bool k_back = ( List::is_doubly ||
                                         List::is_xor );
        static constexpr bool k_tail = has_tail_pointer<List>::value;

        // m_run
        //   method: the edits from one seed; true when the two never differed.
        bool m_run(
            unsigned _seed,
            int      _steps
        )
        {
            const int alive = DElement::alive;

            {
                List       lists[2];
                model_type models[2];

                m_random.seed(_seed);
                m_failed.clear();

                for (int step = 0;
                     ( (step < _steps) &&
                       (m_failed.empty()) );
                     ++step)
                {
                    const int edit = m_below(k_edits);

                    m_edit(edit,
                           lists[0],
                           lists[1],
                           models[0],
                           models[1]);
                    m_compare(lists[0],
                              models[0]);
                    m_compare(lists[1],
                              models[1]);

                    if (m_below(4) == 0)
                    {
                        std::swap(lists[0],
                                  lists[1]);
                        std::swap(models[0],
                                  models[1]);
                        m_compare(lists[0],
                                  models[0]);
                        m_compare(lists[1],
                                  models[1]);
                    }

                    if (!m_failed.empty())
                    {
                        m_failed += " after edit " + std::to_string(edit)
                                  + " at step "    + std::to_string(step)
                                  + " of seed "    + std::to_string(_seed);
                    }
                }
            }

            if ( (m_failed.empty()) &&
                 (DElement::alive != alive) )
            {
                m_failed = "elements left alive, seed " + std::to_string(_seed);
            }

            return m_failed.empty();
        }

        std::string m_failed;

    private:
        static constexpr int k_edits = 33;

        // m_below
        //   method: a random int from 0 up to, not including, the limit.
        int m_below(
            int _limit
        )
        {
            return static_cast<int>(m_random() % static_cast<unsigned>(_limit));
        }

        // m_make
        //   method: an element of a random value, with a tag no other has.
        DElement m_make()
        {
            return DElement(m_below(9),
                            ++m_tag);
        }

        // m_expect
        //   method: keeps the first thing that did not hold.
        void m_expect(
            bool        _held,
            const char* _what
        )
        {
            if ( (!_held) &&
                 (m_failed.empty()) )
            {
                m_failed = _what;
            }

            return;
        }

        // m_has_room
        //   method: whether so many more elements fit; always, in a list that
        // grows.
        bool m_has_room(
            const List& _list,
            std::size_t _count
        ) const
        {
            return ( (!List::is_fixed) ||
                     (_list.size() + _count <= _list.capacity()) );
        }

        // m_grow
        //   method: runs an edit that adds one element. It must fail, changing
        // nothing, when a fixed list is full.
        template<typename Edit,
                 typename Model>
        void m_grow(
            List& _list,
            Edit  _edit,
            Model _model
        )
        {
            if (m_has_room(_list,
                           1u))
            {
                _edit();
                _model();

                return;
            }

            bool refused = false;

            try
            {
                _edit();
            }
            catch (const std::length_error&)
            {
                refused = true;
            }

            m_expect(refused,
                     "a full list took an element");

            return;
        }

        // m_edit
        //   method: one random edit of a list and its model.
        void m_edit(
            int         _edit,
            List&       _a,
            List&       _b,
            model_type& _ma,
            model_type& _mb
        )
        {
            const int   size = static_cast<int>(_ma.size());
            const int   at   = m_below(size + 1);
            auto        pos  = std::next(_a.begin(),
                                         at);
            auto        mpos = std::next(_ma.begin(),
                                         at);

            switch (_edit)
            {
                case 0:
                case 1:
                {
                    const DElement value = m_make();

                    m_grow(_a,
                           [&]()
                           {
                               _a.push_front(value);
                           },
                           [&]()
                           {
                               _ma.push_front(value);
                           });
                    break;
                }
                case 2:
                {
                    DElement value = m_make();
                    DElement twin  = value;

                    m_grow(_a,
                           [&]()
                           {
                               _a.push_front(std::move(value));
                           },
                           [&]()
                           {
                               _ma.push_front(std::move(twin));
                           });
                    break;
                }
                case 3:
                case 4:
                case 5:
                {
                    if constexpr (k_tail)
                    {
                        DElement value = m_make();
                        DElement twin  = value;

                        m_grow(_a,
                               [&]()
                               {
                                   (_edit == 3)
                                       ? _a.push_back(value)
                                       : _a.push_back(std::move(value));
                               },
                               [&]()
                               {
                                   _ma.push_back(std::move(twin));
                               });
                    }

                    break;
                }
                case 6:
                {
                    if (size > 0)
                    {
                        _a.pop_front();
                        _ma.pop_front();
                    }

                    break;
                }
                case 7:
                {
                    if constexpr (k_back)
                    {
                        if (size > 0)
                        {
                            _a.pop_back();
                            _ma.pop_back();
                        }
                    }

                    break;
                }
                case 8:
                case 9:
                case 10:
                {
                    DElement value = m_make();
                    DElement twin  = value;

                    m_grow(_a,
                           [&]()
                           {
                               auto made = (_edit == 8)
                                   ? _a.insert(pos,
                                               value)
                                   : _a.insert(pos,
                                               std::move(value));

                               m_walk_from(_a,
                                           made,
                                           at);
                           },
                           [&]()
                           {
                               _ma.insert(mpos,
                                          std::move(twin));
                           });
                    break;
                }
                case 11:
                {
                    // an element of the list itself
                    if (size > 0)
                    {
                        m_grow(_a,
                               [&]()
                               {
                                   _a.insert(pos,
                                             _a.front());
                               },
                               [&]()
                               {
                                   _ma.insert(mpos,
                                              _ma.front());
                               });
                    }

                    break;
                }
                case 12:
                case 13:
                {
                    if (at < size)
                    {
                        auto next = _a.erase(pos);

                        _ma.erase(mpos);
                        m_walk_from(_a,
                                    next,
                                    at);
                    }

                    break;
                }
                case 14:
                {
                    const int count = m_below(size - at + 1);
                    auto      next  = _a.erase(pos,
                                               std::next(pos,
                                                         count));

                    _ma.erase(mpos,
                              std::next(mpos,
                                        count));
                    m_walk_from(_a,
                                next,
                                at);
                    break;
                }
                case 15:
                {
                    if (m_has_room(_a,
                                   _b.size()))
                    {
                        _a.splice(pos,
                                  _b);
                        _ma.splice(mpos,
                                   _mb);
                    }

                    break;
                }
                case 16:
                case 17:
                {
                    if ( (!_mb.empty()) &&
                         (m_has_room(_a,
                                     1u)) )
                    {
                        const int from = m_below(static_cast<int>(_mb.size()));

                        _a.splice(pos,
                                  _b,
                                  std::next(_b.begin(),
                                            from));
                        _ma.splice(mpos,
                                   _mb,
                                   std::next(_mb.begin(),
                                             from));
                    }

                    break;
                }
                case 18:
                case 19:
                {
                    if (size > 0)
                    {
                        const int from = m_below(size);

                        _a.splice(pos,
                                  _a,
                                  std::next(_a.begin(),
                                            from));
                        _ma.splice(mpos,
                                   _ma,
                                   std::next(_ma.begin(),
                                             from));
                    }

                    break;
                }
                case 20:
                {
                    _a.sort();
                    _ma.sort();
                    break;
                }
                case 21:
                {
                    _a.sort(std::greater<DElement>());
                    _ma.sort(std::greater<DElement>());
                    break;
                }
                case 22:
                {
                    if constexpr (k_back)
                    {
                        _a.reverse();
                        _ma.reverse();
                    }

                    break;
                }
                case 23:
                {
                    _a.unique();
                    _ma.unique();
                    break;
                }
                case 24:
                {
                    if (size > 0)
                    {
                        const DElement value = _ma.front();

                        // the argument goes with the elements it picks
                        _a.remove(_a.front());
                        _ma.remove(value);
                    }

                    break;
                }
                case 25:
                {
                    const int  digit = m_below(3);
                    const auto picks = [digit](const DElement& _element)
                    {
                        return ((_element.value % 3) == digit);
                    };

                    _a.remove_if(picks);
                    _ma.remove_if(picks);
                    break;
                }
                case 26:
                {
                    m_replace(_a,
                              _b,
                              _ma,
                              _mb);
                    break;
                }
                case 27:
                {
                    m_throw_in_sort(_a,
                                    _ma);
                    break;
                }
                case 28:
                {
                    m_throw_in_copy(_a,
                                    _b,
                                    _ma);
                    break;
                }
                case 29:
                {
                    if (m_has_room(_a,
                                   _b.size()))
                    {
                        _a.sort();
                        _ma.sort();
                        _b.sort();
                        _mb.sort();
                        _a.merge(_b);
                        _ma.merge(_mb);
                    }

                    break;
                }
                case 30:
                {
                    // the end of itself, before its beginning
                    if (size > 0)
                    {
                        _a.splice(_a.begin(),
                                  _a,
                                  std::next(_a.begin(),
                                            size - 1));
                        _ma.splice(_ma.begin(),
                                   _ma,
                                   std::prev(_ma.end()));
                    }

                    break;
                }
                case 31:
                {
                    const std::size_t turn =
                        static_cast<std::size_t>(m_below(12));
                    const bool        left = (m_below(2) == 0);

                    left ? _a.rotate_left(turn) : _a.rotate_right(turn);

                    if (size > 0)
                    {
                        const int by = static_cast<int>(turn) % size;

                        std::rotate(_ma.begin(),
                                    std::next(_ma.begin(),
                                              left ? by : ((size - by) % size)),
                                    _ma.end());
                    }

                    break;
                }
                default:
                {
                    m_shift(_a,
                            _ma);
                    break;
                }
            }

            return;
        }

        // m_replace
        //   method: every way to give a list other elements.
        void m_replace(
            List&       _a,
            List&       _b,
            model_type& _ma,
            model_type& _mb
        )
        {
            switch (m_below(7))
            {
                case 0:
                {
                    _a  = _b;
                    _ma = _mb;
                    break;
                }
                case 1:
                {
                    _a  = std::move(_b);
                    _ma = std::move(_mb);
                    _mb.clear();
                    break;
                }
                case 2:
                {
                    List copied(_b);

                    m_compare(copied,
                              _mb);
                    _a  = std::move(copied);
                    _ma = _mb;
                    break;
                }
                case 3:
                {
                    List taken(std::move(_a));

                    m_expect(_a.empty(),
                             "a list moved from is not empty");
                    m_compare(taken,
                              _ma);
                    _a.splice(_a.begin(),
                              taken);
                    break;
                }
                case 4:
                {
                    const DElement one = m_make();
                    const DElement two = m_make();

                    _a  = { one, two, one };
                    _ma = { one, two, one };
                    break;
                }
                case 5:
                {
                    List made(_mb.begin(),
                              _mb.end());

                    m_compare(made,
                              _mb);
                    break;
                }
                default:
                {
                    List& self = _a;

                    _a = self;
                    m_compare(_a,
                              _ma);

                    if (m_below(3) == 0)
                    {
                        _a.clear();
                        _ma.clear();
                    }

                    break;
                }
            }

            return;
        }

        // m_shift
        //   method: a shift, filled with one of the list's own elements.
        void m_shift(
            List&       _a,
            model_type& _ma
        )
        {
            // nothing to fill with
            if (_ma.empty())
            {
                return;
            }

            const int  size  = static_cast<int>(_ma.size());
            const int  count = m_below(size + 2);
            const int  own   = m_below(size);
            const int  gone  = (count < size) ? count : size;
            const bool right = ( (k_back) &&
                                 (m_below(2) == 0) );

            const DElement fill = *std::next(_ma.begin(),
                                             own);

            if constexpr (k_back)
            {
                if (right)
                {
                    _a.shift_right(static_cast<std::size_t>(count),
                                   *std::next(_a.begin(),
                                              own));
                    _ma.erase(std::prev(_ma.end(),
                                        gone),
                              _ma.end());
                    _ma.insert(_ma.begin(),
                               static_cast<std::size_t>(gone),
                               fill);
                }
            }

            if (!right)
            {
                _a.shift_left(static_cast<std::size_t>(count),
                              *std::next(_a.begin(),
                                         own));
                _ma.erase(_ma.begin(),
                          std::next(_ma.begin(),
                                    gone));
                _ma.insert(_ma.end(),
                           static_cast<std::size_t>(gone),
                           fill);
            }

            return;
        }

        // m_throw_in_sort
        //   method: a comparison that throws part of the way loses no element.
        void m_throw_in_sort(
            List&       _a,
            model_type& _ma
        )
        {
            int left = m_below(12);

            try
            {
                _a.sort([&left](const DElement& _x, const DElement& _y)
                        {
                            if (left-- == 0)
                            {
                                throw DThrown();
                            }

                            return (_x < _y);
                        });
            }
            catch (const DThrown&)
            {}

            // in an order that does not depend on what became of the first
            _a.sort([](const DElement& _x, const DElement& _y)
                    {
                        return (_x.tag < _y.tag);
                    });
            _ma.sort([](const DElement& _x, const DElement& _y)
                     {
                         return (_x.tag < _y.tag);
                     });

            return;
        }

        // m_throw_in_copy
        //   method: a copy that throws leaves the list it goes into as it was,
        // and a constructor nothing at all.
        void m_throw_in_copy(
            List&       _a,
            const List& _b,
            model_type& _ma
        )
        {
            const DElement value = m_make();
            bool           threw = false;

            DElement::copies = 0;

            try
            {
                if (m_has_room(_a,
                               1u))
                {
                    _a.push_front(value);
                }
                else
                {
                    throw DThrown();
                }
            }
            catch (const DThrown&)
            {
                threw = true;
            }

            m_expect(threw,
                     "a copy that threw was not reported");
            DElement::copies = _b.empty()
                ? -1
                : m_below(static_cast<int>(_b.size()));

            try
            {
                List copied(_b);

                m_expect(_b.empty(),
                         "a copy that threw was not reported");
            }
            catch (const DThrown&)
            {}

            DElement::copies = -1;
            m_compare(_a,
                      _ma);

            return;
        }

        // m_walk_from
        //   method: an iterator an edit returned must be at _at, and good to
        // the end of the list and back.
        template<typename Iterator>
        void m_walk_from(
            List&    _list,
            Iterator _from,
            int      _at
        )
        {
            auto walked = _list.begin();
            int  steps  = 0;

            for (; steps < _at; ++steps)
            {
                ++walked;
            }

            m_expect(walked == _from,
                     "an edit returned the wrong place");

            for (; _from != _list.end(); ++_from, ++walked, ++steps)
            {
                m_expect(walked == _from,
                         "a returned iterator strayed");
            }

            m_expect(static_cast<std::size_t>(steps) == _list.size(),
                     "a returned iterator did not reach the end");

            if constexpr (k_back)
            {
                for (; steps > 0; --steps)
                {
                    --_from;
                }

                m_expect(_from == _list.begin(),
                         "a returned iterator did not come back");
            }

            return;
        }

        // m_compare
        //   method: a list against its model, forward, backward, by its ends
        // and by its links.
        void m_compare(
            const List&       _list,
            const model_type& _model
        )
        {
            m_expect(_list.size() == _model.size(),
                     "sizes differ");
            m_expect(_list.empty() == _model.empty(),
                     "empty() is wrong");

            auto        it    = _list.begin();
            auto        ahead = _list.end();
            std::size_t count = 0u;

            for (const DElement& expected : _model)
            {
                if (it == ahead)
                {
                    m_expect(false,
                             "the list ends early");

                    return;
                }

                m_expect(it->same(expected),
                         "elements differ");
                ++it;
                ++count;
            }

            m_expect(it == ahead,
                     "the list ends late");
            m_expect(count == _model.size(),
                     "the walk is short");

            if constexpr (k_back)
            {
                auto back = _list.rbegin();

                for (auto expected = _model.rbegin();
                     expected != _model.rend();
                     ++expected, ++back)
                {
                    if (back == _list.rend())
                    {
                        m_expect(false,
                                 "the list ends early, backward");

                        return;
                    }

                    m_expect(back->same(*expected),
                             "elements differ, backward");
                    --ahead;
                    m_expect(ahead->same(*expected),
                             "elements differ, by --");
                }

                m_expect(back == _list.rend(),
                         "the list ends late, backward");
                m_expect(ahead == _list.begin(),
                         "-- does not reach begin()");

                for (std::size_t left = count; left > 0u; --left)
                {
                    --back;
                }

                m_expect(back == _list.rbegin(),
                         "-- does not reach rbegin()");
            }

            if (!_model.empty())
            {
                m_expect(_list.front().same(_model.front()),
                         "front() is wrong");

                if constexpr (k_tail)
                {
                    m_expect(_list.back().same(_model.back()),
                             "back() is wrong");
                }

                m_links(_list);
            }

            return;
        }

        // m_links
        //   method: what the first and last nodes are linked to.
        void m_links(
            const List& _list
        )
        {
            if constexpr (!List::is_xor)
            {
                const auto* first = _list.begin().node();
                const auto* last  = first;

                for (auto it = _list.begin(); it != _list.end(); ++it)
                {
                    last = it.node();
                }

                m_expect(List::is_circular
                             ? (last->next == first)
                         : List::has_tail_sentinel
                             ? ( (last->next != nullptr) &&
                                 (last->next->m_is_sentinel) )
                             : (last->next == nullptr),
                         "the last node is linked wrong");

                if constexpr (List::is_doubly)
                {
                    m_expect(List::is_circular
                                 ? (first->prev == last)
                             : List::has_head_sentinel
                                 ? ( (first->prev != nullptr)      &&
                                     (first->prev->m_is_sentinel)  &&
                                     (first->prev->next == first) )
                                 : (first->prev == nullptr),
                             "the first node is linked wrong");
                }
            }

            return;
        }

        std::mt19937 m_random;
        int          m_tag = 0;
    };

    // run_shape
    //   function: one shape of a direction, by its number: bit 0 is a ring,
    // which takes no sentinel; bits 1 and 2 the sentinels; bit 3 a pool.
    template<DLinkedListOption Direction,
             unsigned          Shape>
    bool
    run_shape()
    {
        constexpr DLinkedListOption k_ends[3] =
        {
            DLinkedListOption::head_only,
            DLinkedListOption::tail_only,
            DLinkedListOption::head_and_tail
        };
        constexpr DLinkedListOption k_sentinel[4] =
        {
            DLinkedListOption::none,
            DLinkedListOption::head_sentinel,
            DLinkedListOption::tail_sentinel,
            DLinkedListOption::both_sentinels
        };
        constexpr DLinkedListOption k_flags =
            Direction                       |
            k_ends[Shape % 3u]              |
            k_sentinel[(Shape / 2u) % 4u]   |
            ( ((Shape % 2u) == 1u) ? DLinkedListOption::circular
                                   : DLinkedListOption::none );
        constexpr std::size_t k_capacity = (Shape >= 8u) ? 20u : 0u;

        using list_type = DLinkedList<
            DElement, k_flags, (k_capacity > 0u) ? 0x020u : 0u, k_capacity>;

        DRun<list_type> run;

        for (unsigned seed = 0u; seed < 12u; ++seed)
        {
            if (!run.m_run(seed,
                           300))
            {
                std::printf("    shape %u: %s\n",
                            Shape,
                            run.m_failed.c_str());

                return false;
            }
        }

        return true;
    }

    // run_direction
    //   function: every shape of a direction.
    template<DLinkedListOption Direction>
    bool
    run_direction()
    {
        return ( (run_shape<Direction, 0u>())   &&
                 (run_shape<Direction, 1u>())   &&
                 (run_shape<Direction, 2u>())   &&
                 (run_shape<Direction, 4u>())   &&
                 (run_shape<Direction, 6u>())   &&
                 (run_shape<Direction, 8u>())   &&
                 (run_shape<Direction, 9u>())   &&
                 (run_shape<Direction, 10u>())  &&
                 (run_shape<Direction, 12u>())  &&
                 (run_shape<Direction, 14u>()) );
    }

}  // namespace

/*
tests_linked_list_model_singly
  The singly-linked lists' edits against std::list's.
  Tests the following:
  - each edit leaves the elements, their order and the links std::list's would
  - an edit's iterator stands where it says, and is good to the end
  - a copy that throws changes nothing, and a constructor leaves nothing
  - a fixed list refuses the element past its capacity
*/
bool
tests_linked_list_model_singly()
{
    D_LL_CHECK(run_direction<DLinkedListOption::singly>());

    return true;
}

/*
tests_linked_list_model_doubly
  The doubly-linked lists' edits against std::list's.
  Tests the following:
  - as the singly-linked lists', and walked backward
*/
bool
tests_linked_list_model_doubly()
{
    D_LL_CHECK(run_direction<DLinkedListOption::doubly>());

    return true;
}

/*
tests_linked_list_model_xor
  The XOR-linked lists' edits against std::list's.
  Tests the following:
  - as the doubly-linked lists'
*/
bool
tests_linked_list_model_xor()
{
    D_LL_CHECK(run_direction<DLinkedListOption::xor_linked>());

    return true;
}

NS_END  // testing
NS_END  // djinterp
