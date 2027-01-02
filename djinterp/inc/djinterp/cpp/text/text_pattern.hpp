/*******************************************************************************
* djinterp [text]                                               text_pattern.hpp
*
* Marker-aware text pattern engine.
*   Given a template literal whose captures are marked %key% by default,
* DTextPattern compiles the literal into an alternating sequence of literal and
* capture segments and exposes the four pattern faces:
*
*     1. predicate  — does input conform to the pattern?
*     2. extractor  — return the bindings the input represents.
*     3. renderer   — produce text from a binding map.
*     4. rewrite    — splice a new value for one key into existing text,
*                     preserving every other capture.
*
*   DTextPattern is the inverse of DTextTemplate (text_template.hpp): one
* literal can drive both, the template generating text and the pattern parsing
* it back. DTextTemplate marks its keys {key}, so the pattern to pair with it is
* make_curly_pattern's. DTextTemplate also trims the blanks inside the braces
* and reads {{ and }} as escapes; a pattern does neither.
*
*   Marker syntax. Markers default to "%" / "%" (D_TEXT_PAT_DEFAULT_PREFIX and
* _SUFFIX). They are configurable via set_markers(). An escape character
* (default: '\') preceding a prefix marker suppresses capture and matches the
* prefix literally.
*
*   Capture boundaries. Captures are lazy — a capture extends from its start
* position up to the next literal segment. Two adjacent captures (with no
* literal between them) are malformed and rejected at compile time.
*   So a capture never holds the literal that follows it: in "%dir%/%file%", dir
* stops at the first '/'. Nor does a match try a later occurrence: "%a%-%b%."
* does not match "x-y.z.", because b stops at the first '.' and the input goes
* on.
*
* HOW TO USE
* ----------
*   Make a pattern from a literal with its captures marked, then use whichever
* face is needed:
*
*     DTextPattern p("revised: %year%.%month%.%day%");
*
*     // predicate face
*     if (p("revised: 2026.10.02")) { ... }
*
*     // extractor face
*     auto r = p.extract("revised: 2026.10.02");
*     if (r.m_matched)
*     {
*         std::string month = *r.m_captures.find("month");  // "10"
*         // ...
*     }
*
*     // renderer face
*     DPatternCaptureMap<std::string, std::string> b;
*     b.set("year",  "2026");
*     b.set("month", "11");
*     b.set("day",   "13");
*     std::string s = p.render(b);  // "revised: 2026.11.13"
*
*     // rewrite face
*     std::string fixed = p.rewrite("revised: 2026.10.02", "day", "03");
*     // fixed == "revised: 2026.10.03"
*
* OPTIONS
* -------
*   The markers and the escape character, set at run time with set_markers;
* make_curly_pattern, make_dollar_pattern and make_mustache_pattern choose them
* at construction.
*
* CONFIGURATION
* -------------
*   D_TEXT_PAT_DEFAULT_PREFIX, D_TEXT_PAT_DEFAULT_SUFFIX and
* D_TEXT_PAT_DEFAULT_ESCAPE, defined before the include, set the default markers
* ("%", "%") and escape ('\').
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/text/text_pattern.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DEFAULTS
    --------
2.  COMPILED SEGMENT
    ----------------
3.  TEXT PATTERN
    ------------
4.  CONCAT
    ------
5.  CONVENIENCE FACTORIES
    ---------------------
*/

#ifndef DJINTERP_TEXT_PATTERN_HPP
#define DJINTERP_TEXT_PATTERN_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
// djinterp
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <utility>  // std::move
#include <vector>   // std::vector
// djinterp
#include "../djinterp.hpp"                  // framework root
#include "../paradigm/pattern/pattern.hpp"  // DPattern<>, DPattern*
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t


NS_DJINTERP


//==============================================================================
// 1.  DEFAULTS
//==============================================================================

#ifndef D_TEXT_PAT_DEFAULT_PREFIX
    #define D_TEXT_PAT_DEFAULT_PREFIX    "%"
#endif  // D_TEXT_PAT_DEFAULT_PREFIX

#ifndef D_TEXT_PAT_DEFAULT_SUFFIX
    #define D_TEXT_PAT_DEFAULT_SUFFIX    "%"
#endif  // D_TEXT_PAT_DEFAULT_SUFFIX

#ifndef D_TEXT_PAT_DEFAULT_ESCAPE
    #define D_TEXT_PAT_DEFAULT_ESCAPE    '\\'
#endif  // D_TEXT_PAT_DEFAULT_ESCAPE


//==============================================================================
// 2.  COMPILED SEGMENT
//==============================================================================

NS_INTERNAL

    // DTextPatternSegmentKind
    //   enum: kind of a compiled segment within a DTextPattern.
    enum DTextPatternSegmentKind : re_std::uint8_t
    {
        text_pattern_segment_literal = 0,
        text_pattern_segment_capture = 1
    };

    // DTextPatternSegment
    //   struct: a single segment of a compiled DTextPattern.
    // For literal segments, `text` is the literal to match.  For
    // capture segments, `text` is the key name.
    struct DTextPatternSegment
    {
        DTextPatternSegmentKind     kind;
        std::string                 text;

        /**
         * @brief Constructs an empty literal segment.
         */
        DTextPatternSegment()
            : kind(text_pattern_segment_literal),
              text()
        {}

        /**
         * @brief Constructs a segment.
         *
         * @param[in] _kind  literal or capture.
         * @param[in] _text  a literal's text or a capture's key.
         */
        DTextPatternSegment(
            DTextPatternSegmentKind _kind,
            std::string             _text
        )
            : kind(_kind),
              text(std::move(_text))
        {}
    };

NS_END  // internal


//==============================================================================
// 3.  TEXT PATTERN
//==============================================================================

// DTextPattern
//   class: marker-aware text pattern engine deriving from the
// generic DPattern<> CRTP base.  Compiles a template literal once
// at construction; subsequent match / extract / render / rewrite
// operations are O(n * s) where n is the input size and s is the
// segment count.
class DTextPattern : public DPattern<DTextPattern>
{
public:
    using input_type        = std::string;
    using key_type          = std::string;
    using value_type        = std::string;
    using size_type         = std::size_t;
    using capture_map_type  = DPatternCaptureMap<key_type, value_type>;
    using match_result_type =
        DPatternMatchResult<key_type, value_type>;

    // construction

    /**
     * @brief Constructs an empty pattern with the default markers, "%" and "%",
     *        and the default escape, '\\'.
     */
    DTextPattern()
        : m_literal (),
          m_prefix  (D_TEXT_PAT_DEFAULT_PREFIX),
          m_suffix  (D_TEXT_PAT_DEFAULT_SUFFIX),
          m_escape  (D_TEXT_PAT_DEFAULT_ESCAPE),
          m_segments(),
          m_compile_status(DPatternStatusOk)
    {}

    /**
     * @brief Constructs a pattern with the default markers and escape, and
     *        compiles it.
     *
     * @param[in] _literal  the pattern's text.
     */
    explicit
    DTextPattern(
        std::string _literal
    )
        : m_literal (std::move(_literal)),
          m_prefix  (D_TEXT_PAT_DEFAULT_PREFIX),
          m_suffix  (D_TEXT_PAT_DEFAULT_SUFFIX),
          m_escape  (D_TEXT_PAT_DEFAULT_ESCAPE),
          m_segments(),
          m_compile_status(DPatternStatusOk)
    {
        m_compile();
    }

    /**
     * @brief Constructs a pattern with markers of the caller's and the default
     *        escape, and compiles it.
     *
     * @param[in] _literal  the pattern's text.
     * @param[in] _prefix   what opens a capture.
     * @param[in] _suffix   what closes it.
     */
    DTextPattern(
        std::string _literal,
        std::string _prefix,
        std::string _suffix
    )
        : m_literal (std::move(_literal)),
          m_prefix  (std::move(_prefix)),
          m_suffix  (std::move(_suffix)),
          m_escape  (D_TEXT_PAT_DEFAULT_ESCAPE),
          m_segments(),
          m_compile_status(DPatternStatusOk)
    {
        m_compile();
    }

    /**
     * @brief Constructs a pattern with markers and an escape of the caller's,
     *        and compiles it once.
     *
     * @param[in] _literal  the pattern's text.
     * @param[in] _prefix   what opens a capture.
     * @param[in] _suffix   what closes it.
     * @param[in] _escape   what, before the prefix, makes it literal; '\0' for
     *                      none.
     */
    DTextPattern(
        std::string _literal,
        std::string _prefix,
        std::string _suffix,
        char        _escape
    )
        : m_literal (std::move(_literal)),
          m_prefix  (std::move(_prefix)),
          m_suffix  (std::move(_suffix)),
          m_escape  (_escape),
          m_segments(),
          m_compile_status(DPatternStatusOk)
    {
        m_compile();
    }

    // marker configuration

    /**
     * @brief Gives the marker that opens a capture.
     *
     * @return the prefix.
     */
    D_NODISCARD
    const std::string& prefix() const
    {
        return m_prefix;
    }

    /**
     * @brief Gives the marker that closes a capture.
     *
     * @return the suffix.
     */
    D_NODISCARD
    const std::string& suffix() const
    {
        return m_suffix;
    }

    /**
     * @brief Changes the markers and recompiles the pattern.
     *
     * @param[in] _prefix  what opens a capture.
     * @param[in] _suffix  what closes it.
     */
    void set_markers(
        const std::string& _prefix,
        const std::string& _suffix
    )
    {
        m_prefix = _prefix;
        m_suffix = _suffix;

        m_compile();

        return;
    }

    // escape configuration

    /**
     * @brief Gives the escape character.
     *
     * @return the escape; '\0' for none.
     */
    D_NODISCARD
    char escape() const
    {
        return m_escape;
    }

    /**
     * @brief Changes the escape character and recompiles the pattern.
     *
     * @param[in] _ch  the escape; '\0' turns escapes off.
     */
    void set_escape(
        char _ch
    )
    {
        m_escape = _ch;

        m_compile();

        return;
    }

    // CRTP face: do_match

    /**
     * @brief Tells whether text conforms to the whole pattern, from its start
     *        to its end; find() matches part of it.
     *
     * @param[in] _in  the text.
     * @return true if it conforms; false too for a pattern that did not
     *         compile.
     */
    D_NODISCARD
    bool do_match(
        const std::string& _in
    ) const
    {
        if (m_compile_status != DPatternStatusOk)
        {
            return false;
        }

        capture_map_type discard;
        size_type        end_pos = 0;

        if (!m_run_segments(_in,
                            0,
                            end_pos,
                            discard))
        {
            return false;
        }

        // require full consumption of the input
        return (end_pos == _in.size());
    }

    // CRTP face: do_extract

    /**
     * @brief Matches text and gives the captures.
     *
     * @param[in] _in  the text.
     * @return the result: matched and its captures, or not matched with a
     *         status saying why; a pattern that did not compile gives its
     *         compile status.
     */
    D_NODISCARD
    match_result_type do_extract(
        const std::string& _in
    ) const
    {
        if (m_compile_status != DPatternStatusOk)
        {
            return match_result_type(m_compile_status);
        }

        capture_map_type captures;
        size_type        end_pos = 0;

        if (!m_run_segments(_in,
                            0,
                            end_pos,
                            captures))
        {
            return match_result_type(DPatternStatusNoMatch);
        }

        if (end_pos != _in.size())
        {
            return match_result_type(DPatternStatusNoMatch);
        }

        return match_result_type(std::move(captures));
    }

    // CRTP face: do_render

    /**
     * @brief Writes text by walking the compiled segments: literals verbatim,
     *        each capture's bound value in its place; a capture not bound
     *        writes nothing.
     *
     * @param[in] _captures  the values, by key.
     * @return the text.
     */
    D_NODISCARD
    std::string do_render(
        const capture_map_type& _captures
    ) const
    {
        std::string out;

        out.reserve(m_literal.size());

        for (const auto& seg : m_segments)
        {
            if (seg.kind == internal::text_pattern_segment_literal)
            {
                out.append(seg.text);
            }
            else
            {
                const std::string* v = _captures.find(seg.text);

                if (v != D_NULLPTR)
                {
                    out.append(*v);
                }
            }
        }

        return out;
    }

    // CRTP face: do_rewrite

    /**
     * @brief Parses text, replaces one capture's value, and renders the result.
     *
     * @param[in] _in     the text.
     * @param[in] _key    the capture's key.
     * @param[in] _value  its new value.
     * @return the new text; `_in` itself where it does not match the pattern.
     */
    D_NODISCARD
    std::string do_rewrite(
        const std::string& _in,
        const std::string& _key,
        const std::string& _value
    ) const
    {
        match_result_type r = do_extract(_in);

        if (!r.m_matched)
        {
            return _in;
        }

        r.m_captures.set(_key,
                         _value);

        return do_render(r.m_captures);
    }

    // find (partial match)

    /**
     * @brief Scans text for the pattern's first occurrence.
     *
     * @param[in]  _in   the text.
     * @param[out] _pos  where the occurrence starts, on success.
     * @param[out] _out  the captures, on success; a no-match result otherwise.
     * @return true if an occurrence was found.
     */
    bool find(
        const std::string& _in,
        size_type&         _pos,
        match_result_type& _out
    ) const
    {
        if (m_compile_status != DPatternStatusOk)
        {
            _out = match_result_type(m_compile_status);

            return false;
        }

        // determine the longest leading literal to anchor the search
        std::string anchor;

        if ( (!m_segments.empty()) &&
             (m_segments.front().kind ==
              internal::text_pattern_segment_literal) )
        {
            anchor = m_segments.front().text;
        }

        size_type start = 0;

        while (start <= _in.size())
        {
            size_type candidate = (anchor.empty())
                                ? start
                                : _in.find(anchor,
                                           start);

            if (candidate == std::string::npos)
            {
                _out = match_result_type(DPatternStatusNoMatch);

                return false;
            }

            capture_map_type captures;
            size_type        end_pos = 0;

            if (m_run_segments(_in,
                               candidate,
                               end_pos,
                               captures))
            {
                _pos = candidate;
                _out = match_result_type(std::move(captures));

                return true;
            }

            // advance past this attempt
            start = candidate + 1;
        }

        _out = match_result_type(DPatternStatusNoMatch);

        return false;
    }

    // accessors

    /**
     * @brief Gives the pattern's text.
     *
     * @return the text.
     */
    D_NODISCARD
    const std::string& literal() const
    {
        return m_literal;
    }

    /**
     * @brief Gives the status the last compile left.
     *
     * @return DPatternStatusOk, or DPatternStatusMalformed.
     */
    D_NODISCARD
    DPatternStatus compile_status() const
    {
        return m_compile_status;
    }

    /**
     * @brief Tells whether the pattern compiled.
     *
     * @return true if it did.
     */
    D_NODISCARD
    bool is_compiled_ok() const
    {
        return (m_compile_status == DPatternStatusOk);
    }

    /**
     * @brief Lists the captures' keys in the order they appear, for diagnostics
     *        and to check that a binding map covers every capture.
     *
     * @return the keys.
     */
    D_NODISCARD
    std::vector<std::string> capture_keys() const
    {
        std::vector<std::string> keys;

        for (const auto& seg : m_segments)
        {
            if (seg.kind == internal::text_pattern_segment_capture)
            {
                keys.push_back(seg.text);
            }
        }

        return keys;
    }

    /**
     * @brief Counts the compiled segments.
     *
     * @return how many.
     */
    D_NODISCARD
    size_type segment_count() const
    {
        return m_segments.size();
    }

private:

    // internal: compilation

    /**
     * @brief Scans the pattern's text into segments: an escape before the
     *        prefix makes the prefix literal, and a prefix with a suffix after
     *        it opens a capture.
     *
     * @note The pattern is marked malformed for an empty marker, and for two
     *       captures with no literal between them.
     */
    void m_compile()
    {
        m_segments.clear();
        m_compile_status = DPatternStatusOk;

        if ( (m_prefix.empty()) ||
             (m_suffix.empty()) )
        {
            m_compile_status = DPatternStatusMalformed;

            return;
        }

        const size_type pfx_len = m_prefix.size();
        const size_type sfx_len = m_suffix.size();
        std::string     buffer;
        size_type       i = 0;

        // tracks whether the last segment emitted was a capture;
        // used to detect adjacent-capture malformation.
        bool last_was_capture = false;

        while (i < m_literal.size())
        {
            // escape: emit the prefix as a literal char and skip
            if ( (m_escape != '\0')                             &&
                 (m_literal[i] == static_cast<char>(m_escape))  &&
                 ((i + 1 + pfx_len) <= m_literal.size())        &&
                 (m_literal.compare(i + 1,
                                    pfx_len,
                                    m_prefix) == 0) )
            {
                buffer.append(m_prefix);
                i += 1 + pfx_len;

                continue;
            }

            // prefix: open a capture
            if ( ((i + pfx_len) <= m_literal.size()) &&
                 (m_literal.compare(i,
                                    pfx_len,
                                    m_prefix) == 0) )
            {
                size_type key_start = i + pfx_len;
                size_type sfx_pos   = m_literal.find(m_suffix,
                                                     key_start);

                if (sfx_pos != std::string::npos)
                {
                    // flush pending literal buffer
                    if (!buffer.empty())
                    {
                        m_segments.emplace_back(
                                       internal::text_pattern_segment_literal,
                                       std::move(buffer));
                        buffer.clear();
                        last_was_capture = false;
                    }

                    // adjacent-capture check
                    if (last_was_capture)
                    {
                        m_compile_status = DPatternStatusMalformed;

                        return;
                    }

                    std::string key = m_literal.substr(key_start,
                                                       sfx_pos - key_start);

                    m_segments.emplace_back(
                                   internal::text_pattern_segment_capture,
                                   std::move(key));

                    last_was_capture = true;
                    i = sfx_pos + sfx_len;

                    continue;
                }
            }

            // ordinary character
            buffer.push_back(m_literal[i]);
            ++i;
        }

        // flush trailing literal buffer
        if (!buffer.empty())
        {
            m_segments.emplace_back(internal::text_pattern_segment_literal,
                                    std::move(buffer));
        }

        return;
    }

    // internal: matching engine

    /**
     * @brief Matches the compiled segments against text from a position,
     *        filling the captures.
     *
     * @note Captures are lazy: each extends to the next occurrence of the
     *       literal after it.
     *
     * @param[in]     _in        the text.
     * @param[in]     _start     where to start.
     * @param[out]    _end_pos   the first position past the match, on success.
     * @param[in,out] _captures  the captures.
     * @return true if the segments matched.
     */
    bool m_run_segments(
        const std::string& _in,
        size_type          _start,
        size_type&         _end_pos,
        capture_map_type&  _captures
    ) const
    {
        size_type pos = _start;

        for (size_type i = 0; i < m_segments.size(); ++i)
        {
            const auto& seg = m_segments[i];

            if (seg.kind == internal::text_pattern_segment_literal)
            {
                if ( (pos + seg.text.size()) > _in.size() )
                {
                    return false;
                }

                if (_in.compare(pos,
                                seg.text.size(),
                                seg.text) != 0)
                {
                    return false;
                }

                pos += seg.text.size();
            }
            else
            {
                // capture: extends to the next literal segment,
                // or to end-of-input for a trailing capture.
                if ( (i + 1) < m_segments.size() )
                {
                    const auto& next = m_segments[i + 1];

                    // adjacency was rejected at compile time; this
                    // is a defensive check.
                    if (next.kind !=
                        internal::text_pattern_segment_literal)
                    {
                        return false;
                    }

                    size_type lit_pos = _in.find(next.text,
                                                 pos);

                    if (lit_pos == std::string::npos)
                    {
                        return false;
                    }

                    _captures.set(seg.text,
                                  _in.substr(pos,
                                             lit_pos - pos));
                    pos = lit_pos;
                }
                else
                {
                    // trailing capture — takes the remainder
                    _captures.set(seg.text,
                                  _in.substr(pos));
                    pos = _in.size();
                }
            }
        }

        _end_pos = pos;

        return true;
    }

    // storage

    std::string                                 m_literal;
    std::string                                 m_prefix;
    std::string                                 m_suffix;
    char                                        m_escape;
    std::vector<internal::DTextPatternSegment>  m_segments;
    DPatternStatus                              m_compile_status;
};


//==============================================================================
// 4.  CONCAT
//==============================================================================

/**
 * @brief Makes a pattern whose text is two patterns' texts joined, with the
 *        left's markers and escape where the two disagree.
 *
 * @note The composition primitive of text: sub-patterns combine into a whole
 *       file's pattern as functions compose into pipelines.
 *
 * @param[in] _left   the first pattern.
 * @param[in] _right  the second.
 * @return the pattern.
 */
D_NODISCARD inline
DTextPattern
concat(
    const DTextPattern& _left,
    const DTextPattern& _right
)
{
    return DTextPattern(_left.literal() + _right.literal(),
                        _left.prefix(),
                        _left.suffix(),
                        _left.escape());
}


//==============================================================================
// 5.  CONVENIENCE FACTORIES
//==============================================================================

/**
 * @brief Makes a pattern with the default markers, "%" and "%".
 *
 * @param[in] _literal  the pattern's text.
 * @return the pattern.
 */
D_NODISCARD inline
DTextPattern
make_pattern(
    const std::string& _literal
)
{
    return DTextPattern(_literal);
}

/**
 * @brief Makes a pattern with "{" and "}" as markers.
 *
 * @param[in] _literal  the pattern's text.
 * @return the pattern.
 */
D_NODISCARD inline
DTextPattern
make_curly_pattern(
    const std::string& _literal
)
{
    return DTextPattern(_literal,
                        "{",
                        "}");
}

/**
 * @brief Makes a pattern with "${" and "}" as markers.
 *
 * @param[in] _literal  the pattern's text.
 * @return the pattern.
 */
D_NODISCARD inline
DTextPattern
make_dollar_pattern(
    const std::string& _literal
)
{
    return DTextPattern(_literal,
                        "${",
                        "}");
}

/**
 * @brief Makes a pattern with "{{" and "}}" as markers, the Mustache and
 *        Handlebars convention.
 *
 * @param[in] _literal  the pattern's text.
 * @return the pattern.
 */
D_NODISCARD inline
DTextPattern
make_mustache_pattern(
    const std::string& _literal
)
{
    return DTextPattern(_literal,
                        "{{",
                        "}}");
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TEXT_PATTERN_HPP
