/*******************************************************************************
* djinterp [text]                                              text_template.hpp
*
* Convenient, high-performance string interpolation.
*   `DTextTemplate` binds a `parser` (parser.hpp), which scans a format string
* with `{key}` placeholders once into a flat segment list, and renders that
* structure against a caller-supplied source (a key -> value lookup), so the
* cost of parsing is paid a single time no matter how often the template is
* rendered. Its call operator is the same operation as a functor: it maps a
* source to the produced string.
*
*   In the vocabulary of template.hpp this is the template-source-sink schema
* specialized to text: the DTextTemplate is the *template* t, a lookup is the
* *source*, the produced string is the *sink*, and the template's call operator
* is the source-transformer F_t = F-hat(t). (The types here are heterogeneous -
* template, source and sink are distinct - so this does not instantiate
* DTemplateSystem, which is the homogeneous-carrier case; it realizes the same
* curry / evaluate factorization by hand.)
*
*   Placeholders:
*     {key}        - substituted with the source's value for `key`
*     { key }      - surrounding whitespace inside the braces is trimmed
*     {{  and  }}  - escaped literal `{` and `}`
*   Parsing is lenient and never throws: an unmatched `{` (or a lone `}`) is
* emitted literally; the first `}` closes a placeholder (no nesting). The bound
* parser stores segments as offsets into the owned format string, so copying or
* moving a DTextTemplate is cheap and never dangles.
*
*   Source contract: any callable `(view_type) -> V` where V is convertible to
* view_type (a string, a string_view, or a C string). Build one inline with the
* initializer_list overloads, or pass a lambda closing over a map. A temporary
* returned by the lookup is lifetime-correct - it is appended before it is
* destroyed.
*
*   Requires C++17 (std::string_view); self-suppresses below it.
*
* HOW TO USE
* ----------
*   Build a DTextTemplate once from a format string and render it against any
* lookup:
*
*     DTextTemplate<> t("Hello, {name}!");
*
*     std::string a = t.render({ { "name", "world" } });
*     std::string b = t([&](std::string_view k)
*                       { return values.at(std::string(k)); });
*
* OPTIONS
* -------
*   The bindings, given at each render.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/text/text_template.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.14
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE PLACEHOLDER PARSER (DPlaceholderParser)
    -------------------------------------------
2.  THE TEMPLATE (DTextTemplate)
    ----------------------------
*/

#ifndef DJINTERP_TEXT_TEMPLATE_HPP
#define DJINTERP_TEXT_TEMPLATE_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>           // std::size_t
#include <initializer_list>  // std::initializer_list
#include <string>            // std::basic_string
#include <string_view>       // std::basic_string_view
#include <utility>           // std::pair
#include <vector>            // std::vector
// djinterp
#include "../djinterp.hpp"  // framework root


// std::string_view is the spine of the source contract; below C++17 this
// module contributes nothing rather than failing to compile.
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

NS_DJINTERP

NS_INTERNAL


//==============================================================================
// 1.  THE PLACEHOLDER PARSER (DPlaceholderParser)
//==============================================================================
// the segment scanner DTextTemplate binds.

// DPlaceholderParser
//   class: scans a format string with `{key}` placeholders ONCE into a flat
// list of literal/key segments, each stored as an (offset, length) into the
// owned format - so copying or moving the parser is cheap and segments never
// dangle.  This is the small, self-contained scanner DTextTemplate was written
// against; it depends only on <string>/<string_view>/<vector> and is
// deliberately decoupled from the parse-combinator subframework (DTextTemplate
// needs a `{key}` scan, not a parser carrier).
//
//   Dialect (matches DTextTemplate's documented contract):
//     {key}        - a key segment named `key`
//     { key }      - surrounding whitespace inside the braces is trimmed
//     {{  }}       - escaped literal `{` / `}` (emitted as a one-char literal)
//   Lenient and never throws: an unmatched `{` with no following `}` is emitted
// literally, a lone `}` is literal, and the first `}` closes a placeholder (no
// nesting).
template<typename Type = char>
class DPlaceholderParser
{
public:
    using char_type   = Type;
    using string_type = std::basic_string<Type>;
    using view_type   = std::basic_string_view<Type>;
    using size_type   = std::size_t;

    // segment
    //   struct: one scanned span - a literal or a key - as an offset and
    // length into the owned format string.  `m_is_key` discriminates the two.
    struct segment
    {
        size_type m_offset;
        size_type m_length;
        bool      m_is_key;

        /**
         * @brief Constructs an empty literal segment at offset 0.
         */
        segment()
            : m_offset(0),
              m_length(0),
              m_is_key(false)
        {}

        /**
         * @brief Constructs a segment.
         *
         * @param[in] _offset  its offset into the owned format.
         * @param[in] _length  its length.
         * @param[in] _is_key  true for a key, false for a literal.
         */
        segment(
            size_type _offset,
            size_type _length,
            bool      _is_key
        )
            : m_offset(_offset),
              m_length(_length),
              m_is_key(_is_key)
        {}
    };

    DPlaceholderParser() = default;

    /**
     * @brief Constructs a parser over a format string, taken over, and scans it
     *        once.
     *
     * @param[in] _format  the format.
     */
    explicit
    DPlaceholderParser(
        string_type _format
    )
        : m_format(static_cast<string_type&&>(_format)),
          m_segments()
    {
        scan();
    }

    /**
     * @brief Constructs a parser over a copy of a format view, and scans it
     *        once.
     *
     * @param[in] _format  the format.
     */
    explicit
    DPlaceholderParser(
        view_type _format
    )
        : m_format(_format.data(),
                   _format.size()),
          m_segments()
    {
        scan();
    }

    /**
     * @brief Constructs a parser over a copy of a C string, and scans it once.
     *
     * @param[in] _format  the format; null reads as empty.
     */
    explicit
    DPlaceholderParser(
        const Type* _format
    )
        : m_format(_format ? string_type(_format) : string_type()),
          m_segments()
    {
        scan();
    }

    /**
     * @brief Gives the scanned segments, literal and key spans, in order.
     *
     * @return the segments.
     */
    D_NODISCARD
    const std::vector<segment>& segments() const
    {
        return m_segments;
    }

    /**
     * @brief Resolves a segment to its view within the owned format: a key's
     *        name, trimmed, or a literal's span, a single character for an
     *        escaped brace.
     *
     * @param[in] _seg  the segment.
     * @return the view.
     */
    D_NODISCARD
    view_type text(
        const segment& _seg
    ) const
    {
        return view_type(m_format.data() + _seg.m_offset,
                         _seg.m_length);
    }

    /**
     * @brief Gives the original format, as owned.
     *
     * @return the format.
     */
    D_NODISCARD
    const string_type& format() const
    {
        return m_format;
    }

    /**
     * @brief Lists the placeholders' names, in the order they appear.
     *
     * @return the names.
     */
    D_NODISCARD
    std::vector<view_type> keys() const
    {
        std::vector<view_type> _out;
        _out.reserve(key_count());

        for (const segment& _seg : m_segments)
        {
            if (_seg.m_is_key)
            {
                _out.push_back(text(_seg));
            }
        }

        return _out;
    }

    /**
     * @brief Totals the bytes the literal segments contribute: the lower bound
     *        DTextTemplate reserves for its output.
     *
     * @return the total.
     */
    D_NODISCARD
    size_type literal_size() const
    {
        size_type _total = 0;

        for (const segment& _seg : m_segments)
        {
            if (!_seg.m_is_key)
            {
                _total += _seg.m_length;
            }
        }

        return _total;
    }

    /**
     * @brief Counts the key segments.
     *
     * @return how many.
     */
    D_NODISCARD
    size_type key_count() const
    {
        size_type _count = 0;

        for (const segment& _seg : m_segments)
        {
            if (_seg.m_is_key)
            {
                ++_count;
            }
        }

        return _count;
    }

    /**
     * @brief Counts the segments, literal and key.
     *
     * @return how many.
     */
    D_NODISCARD
    size_type segment_count() const
    {
        return m_segments.size();
    }

    /**
     * @brief Tells whether the format is empty.
     *
     * @return true if it is.
     */
    D_NODISCARD
    bool empty() const
    {
        return m_format.empty();
    }

private:
    /**
     * @brief Tells whether a character is ASCII whitespace, for trimming a key:
     *        space, tab, line feed, carriage return, form feed or vertical tab.
     *
     * @param[in] _c  the character.
     * @return true if it is.
     */
    static
    bool is_space(
        Type _c
    )
    {
        return ( (_c == static_cast<Type>(' '))   ||
                 (_c == static_cast<Type>('\t'))  ||
                 (_c == static_cast<Type>('\n'))  ||
                 (_c == static_cast<Type>('\r'))  ||
                 (_c == static_cast<Type>('\f'))  ||
                 (_c == static_cast<Type>('\v')) );
    }

    /**
     * @brief Records a literal segment for [_from, _to), if it is not empty.
     *
     * @param[in] _from  its first offset.
     * @param[in] _to    the offset one past its last.
     */
    void push_literal(
        size_type _from,
        size_type _to
    )
    {
        if (_to > _from)
        {
            m_segments.push_back(segment(_from,
                                         _to - _from,
                                         false));
        }

        return;
    }

    /**
     * @brief Splits the format into segments in one pass, as the dialect notes
     *        above say.
     */
    void scan()
    {
        const Type      k_open  = static_cast<Type>('{');
        const Type      k_close = static_cast<Type>('}');
        const size_type n       = m_format.size();
        const Type*     p       = m_format.data();

        size_type i         = 0;
        size_type lit_start = 0;

        while (i < n)
        {
            const Type c = p[i];

            if (c == k_open)
            {
                // escaped '{{' -> one literal '{'
                if ( ((i + 1) < n) &&
                     (p[i + 1] == k_open) )
                {
                    push_literal(lit_start,
                                 i);
                    m_segments.push_back(segment(i,
                                                 1,
                                                 false));
                    i        += 2;
                    lit_start = i;
                    continue;
                }

                // potential key: first '}' (if any) closes it
                size_type j = i + 1;

                while ( (j < n) &&
                        (p[j] != k_close) )
                {
                    ++j;
                }

                if (j < n)
                {
                    push_literal(lit_start,
                                 i);

                    size_type k_begin = i + 1;
                    size_type k_end   = j;

                    while ( (k_begin < k_end) &&
                            (is_space(p[k_begin])) )
                    {
                        ++k_begin;
                    }

                    while ( (k_end > k_begin) &&
                            (is_space(p[k_end - 1])) )
                    {
                        --k_end;
                    }

                    m_segments.push_back(
                        segment(k_begin,
                                k_end - k_begin,
                                true));

                    i         = j + 1;
                    lit_start = i;
                    continue;
                }

                // no closing brace: '{' is literal (stays in the run)
                ++i;
                continue;
            }

            if (c == k_close)
            {
                // escaped '}}' -> one literal '}'
                if ( ((i + 1) < n) &&
                     (p[i + 1] == k_close) )
                {
                    push_literal(lit_start,
                                 i);
                    m_segments.push_back(segment(i,
                                                 1,
                                                 false));
                    i        += 2;
                    lit_start = i;
                    continue;
                }

                // lone '}' is literal
                ++i;
                continue;
            }

            ++i;
        }

        push_literal(lit_start,
                     n);

        return;
    }

    string_type          m_format;
    std::vector<segment> m_segments;
};

NS_END  // internal


//==============================================================================
// 2.  THE TEMPLATE (DTextTemplate)
//==============================================================================

// DTextTemplate
//   class: a format string with `{key}` placeholders, parsed once (by a bound
// `parser`) into a segment list and rendered many times.  `Type` is the
// character type (e.g. char, wchar_t).  Convenient (render against inline
// bindings or any lookup) and high-performance (no per-render parsing;
// offset-based, zero-copy segments; a single output allocation, or none with
// render_to).
template<typename Type = char>
class DTextTemplate
{
public:
    using char_type   = Type;
    using string_type = std::basic_string<Type>;
    using view_type   = std::basic_string_view<Type>;
    using size_type   = std::size_t;
    using parser_type = internal::DPlaceholderParser<Type>;

    // empty template
    DTextTemplate() = default;

    /**
     * @brief Constructs a template from a format string, taken over.
     *
     * @param[in] _format  the format.
     */
    explicit
    DTextTemplate(
        string_type _format
    )
        : m_parser(static_cast<string_type&&>(_format))
    {}

    /**
     * @brief Constructs a template from a copy of a format view.
     *
     * @param[in] _format  the format.
     */
    explicit
    DTextTemplate(
        view_type _format
    )
        : m_parser(_format)
    {}

    /**
     * @brief Constructs a template from a copy of a C string.
     *
     * @param[in] _format  the format; null reads as empty.
     */
    explicit
    DTextTemplate(
        const Type* _format
    )
        : m_parser(_format)
    {}

    /**
     * @brief Appends the interpolation to a buffer, allocating no result; the
     *        buffer is the caller's to size.
     *
     * @tparam        Lookup   a callable from view_type to something
     *                         convertible to view_type.
     * @param[in,out] _out     the buffer.
     * @param[in]     _lookup  what gives each key's value.
     */
    template<typename Lookup>
    void render_to(
        string_type& _out,
        Lookup&&     _lookup
    ) const
    {
        for (const auto& _seg : m_parser.segments())
        {
            const view_type _piece = m_parser.text(_seg);

            // literal: append the source span verbatim
            if (!_seg.m_is_key)
            {
                _out.append(_piece.data(),
                            _piece.size());
                continue;
            }

            // key: append the looked-up value (temporaries stay alive for the
            // append via the forwarding reference)
            auto&&          _value = _lookup(_piece);
            const view_type _view(_value);
            _out.append(_view.data(),
                        _view.size());
        }

        return;
    }

    /**
     * @brief Appends the interpolation of inline bindings to a buffer; a key
     *        the bindings lack gives the empty view.
     *
     * @param[in,out] _out       the buffer.
     * @param[in]     _bindings  the keys and their values.
     */
    void render_to(
        string_type&                                           _out,
        std::initializer_list<std::pair<view_type, view_type>> _bindings
    ) const
    {
        render_to(_out,
                  m_make_lookup(_bindings));

        return;
    }

    /**
     * @brief Interpolates into a fresh string, its capacity reserved up front.
     *
     * @tparam    Lookup   a callable from view_type to something convertible to
     *                     view_type.
     * @param[in] _lookup  what gives each key's value.
     * @return the text.
     */
    template<typename Lookup>
    D_NODISCARD
    string_type render(
        Lookup&& _lookup
    ) const
    {
        string_type _out;
        _out.reserve(m_parser.literal_size()
                     + (m_parser.key_count() * k_value_reserve));
        render_to(_out,
                  static_cast<Lookup&&>(_lookup));

        return _out;
    }

    /**
     * @brief Interpolates inline bindings into a fresh string; a key the
     *        bindings lack gives the empty view.
     *
     * @param[in] _bindings  the keys and their values.
     * @return the text.
     */
    D_NODISCARD
    string_type render(
        std::initializer_list<std::pair<view_type, view_type>> _bindings
    ) const
    {
        return render(m_make_lookup(_bindings));
    }

    /**
     * @brief Renders as a value: the template's face as a functor.
     *
     * @tparam    Lookup   a callable from view_type to something convertible to
     *                     view_type.
     * @param[in] _lookup  what gives each key's value.
     * @return the text.
     */
    template<typename Lookup>
    D_NODISCARD
    string_type operator()(
        Lookup&& _lookup
    ) const
    {
        return render(static_cast<Lookup&&>(_lookup));
    }

    /**
     * @brief Renders inline bindings as a value.
     *
     * @param[in] _bindings  the keys and their values.
     * @return the text.
     */
    D_NODISCARD
    string_type operator()(
        std::initializer_list<std::pair<view_type, view_type>> _bindings
    ) const
    {
        return render(_bindings);
    }

    /**
     * @brief Gives the original format.
     *
     * @return the format.
     */
    D_NODISCARD
    const string_type& format() const
    {
        return m_parser.format();
    }

    /**
     * @brief Gives the bound parser: the format's segments, its key and literal
     *        totals, and each segment's view.
     *
     * @return the parser.
     */
    D_NODISCARD
    const parser_type& parsed() const
    {
        return m_parser;
    }

    /**
     * @brief Lists the placeholders' names, in the order they appear, for
     *        validation.
     *
     * @return the names.
     */
    D_NODISCARD
    std::vector<view_type> keys() const
    {
        return m_parser.keys();
    }

    /**
     * @brief Counts the placeholders.
     *
     * @return how many.
     */
    D_NODISCARD
    size_type key_count() const
    {
        return m_parser.key_count();
    }

    /**
     * @brief Counts the segments, literal and key.
     *
     * @return how many.
     */
    D_NODISCARD
    size_type segment_count() const
    {
        return m_parser.segment_count();
    }

    /**
     * @brief Tells whether the format is empty.
     *
     * @return true if it is.
     */
    D_NODISCARD
    bool empty() const
    {
        return m_parser.empty();
    }

private:
    // k_value_reserve
    //   constant: per-placeholder byte estimate used to size the output buffer.
    static const size_type k_value_reserve = 16;

    /**
     * @brief Makes a lookup that scans inline bindings in order; a missing key
     *        gives the empty view.
     *
     * @note It captures the list by reference, so the list must outlive the
     *       render call, as it does when both are arguments in one statement.
     *
     * @param[in] _bindings  the bindings.
     * @return the lookup.
     */
    static
    auto m_make_lookup(
        const std::initializer_list<std::pair<view_type, view_type>>& _bindings
    )
    {
        return [&_bindings](view_type _key) -> view_type
        {
            for (const std::pair<view_type, view_type>& _entry : _bindings)
            {
                if (_entry.first == _key)
                {
                    return _entry.second;
                }
            }

            return view_type{};
        };
    }

    parser_type m_parser;
};

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

#endif  // floor, for now


#endif  // DJINTERP_TEXT_TEMPLATE_HPP
