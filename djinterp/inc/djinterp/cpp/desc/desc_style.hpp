/*******************************************************************************
* djinterp [desc]                                                 desc_style.hpp
*
*   desc's styles in C++: DStyle, how a session writes, held by value.
*
*   A DStyle is desc_style.h's dj_desc_style and nothing more: the tone,
* how counts and values are written, the serial comma, digit grouping,
* whether replies echo the conversation, how a sum is said, which spelling
* is written where a language has two, how a group's reply names its
* receiver, how a command addresses and a question asks, the folds it
* leaves out, and the constructions it prefers. Its
* setters return the style, so a style is made in one expression. Preferred
* constructions are handles (DConstruction), typed by their language and
* made from its grammar, so a preference names a construction there is.
*
* HOW TO USE
* ----------
*   DStyle().tone(DTone::terse).serial(false).counts(DNumbers::digits) is a
* terse style without the serial comma, counts in digits. Pass it to
* DSessionView::say or run; with echo(true), run's replies follow how the
* conversation is written (DSessionView::heard). DPreferences<lang::english>
* p(en::stack::cl_named); style.prefer(p) says "named" where "called" would do.
* DStyle().address(DAddress::familiar).asking(DAsking::inverted) writes
* French's "Empile 5." and "La pile est-elle vide ?".
*
* OPTIONS
* -------
*   Every member of dj_desc_style, through the setters or core().
*
* CONFIGURATION
* -------------
*   D_CFG_DESC_ECHO builds echo. C++98 or later.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/desc/desc_style.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  VOCABULARY
    ----------
    1.  DTone
    2.  DNumbers
    3.  DSums
    4.  DSpelling
    5.  DNamed
    6.  DAddress
    7.  DAsking
    8.  DConstruction
    9.  DPreferences
2.  STYLES
    ------
    1.  DStyle
*/

#ifndef DJINTERP_DESC_STYLE_HPP
#define DJINTERP_DESC_STYLE_HPP 1

// std
#include <cstddef>  // std::size_t
// djinterp
#include "./desc_common.hpp"  // NS_DESC
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // int64_t, uint8_t


NS_DJINTERP
NS_DESC


//==============================================================================
// 1.  VOCABULARY
//==============================================================================

// 1.1    DTone
//------------------------------------------------------------------------------
// DTone
//   struct: how much a reply says, desc_style.h's D_DESC_TONE_* by name.
struct DTone
{
    enum value
    {
        terse   = D_DESC_TONE_TERSE,
        plain   = D_DESC_TONE_PLAIN,
        elegant = D_DESC_TONE_ELEGANT
    };
};

// 1.2    DNumbers
//------------------------------------------------------------------------------
// DNumbers
//   struct: how numbers are written, D_DESC_NUMBERS_* by name.
struct DNumbers
{
    enum value
    {
        digits   = D_DESC_NUMBERS_DIGITS,
        words    = D_DESC_NUMBERS_WORDS,
        upto     = D_DESC_NUMBERS_UPTO,
        function = D_DESC_NUMBERS_FUNCTION
    };
};

// 1.3    DSums
//------------------------------------------------------------------------------
// DSums
//   struct: how a sum is said, D_DESC_SUMS_* by name: plain, never leaning
// on which operator binds first; written, leaning on it where written math
// does.
struct DSums
{
    enum value
    {
        plain   = D_DESC_SUMS_PLAIN,
        written = D_DESC_SUMS_WRITTEN
    };
};

// 1.4    DSpelling
//------------------------------------------------------------------------------
// DSpelling
//   struct: which spelling is written where a language has two (DS115 C,
// DS173 A), D_DESC_SPELLING_* by name: own, the language's (British English's
// "-ise", French's "je paie"); other, its other (Oxford's "-ize", French's
// "je paye"); ize, other by British English's name for it.
struct DSpelling
{
    enum value
    {
        own   = D_DESC_SPELLING_OWN,
        other = D_DESC_SPELLING_OTHER,
        ize   = D_DESC_SPELLING_IZE
    };
};

// 1.5    DNamed
//------------------------------------------------------------------------------
// DNamed
//   struct: how a group's reply names its receiver among others of its kind
// (DS139 C), D_DESC_NAMED_* by name: name, by what it is called ("Todo holds
// two numbers."), else its place; place, by its place always ("The first
// stack holds two numbers.").
struct DNamed
{
    enum value
    {
        name  = D_DESC_NAMED_NAME,
        place = D_DESC_NAMED_PLACE
    };
};

// 1.6    DAddress
//------------------------------------------------------------------------------
// DAddress
//   struct: how a command addresses the one told (DS123 B), D_DESC_ADDRESS_*
// by name: formal, French's vous ("Empilez 5."); familiar, its tu ("Empile
// 5."); infinitive, as instructions are written ("Empiler 5."). A language
// with one way writes it for each.
struct DAddress
{
    enum value
    {
        formal     = D_DESC_ADDRESS_FORMAL,
        familiar   = D_DESC_ADDRESS_FAMILIAR,
        infinitive = D_DESC_ADDRESS_INFINITIVE
    };
};

// 1.7    DAsking
//------------------------------------------------------------------------------
// DAsking
//   struct: how a question asks (DS123 B), D_DESC_ASKING_* by name: marked,
// French's "Est-ce que la pile est vide ?"; inverted, its "La pile
// est-elle vide ?". A language with one way writes it for each.
struct DAsking
{
    enum value
    {
        marked   = D_DESC_ASKING_MARKED,
        inverted = D_DESC_ASKING_INVERTED
    };
};

// 1.8    DConstruction
//------------------------------------------------------------------------------
// DConstruction
//   struct: a construction of a language's grammar, as a handle: its name
// and its category. desc_gen writes one for every construction a
// language's grammar has (desc_en_grammar.hpp: en::cl_be), so a handle
// names a construction that is there, of that language.
template<typename Language>
struct DConstruction
{
    const char* name;      // "cl.be"
    const char* category;  // "CL"
};

// 1.9    DPreferences
//------------------------------------------------------------------------------
// DPreferences
//   class: constructions a style prefers where they can say a meaning, all
// of one language, as handles: DPreferences<lang::english>(en::d_the). It holds
// their names as the C style takes them, up to Capacity.
template<typename Language,
         std::size_t Capacity = 8>
class DPreferences
{
public:
    /**
     * @brief No preferences.
     */
    DPreferences() D_NOEXCEPT
        : m_count(0)
    {
        m_names[0] = D_NULLPTR;
    }

    /**
     * @brief One preference.
     *
     * @param[in] _first  the construction.
     */
    explicit
    DPreferences(
        const DConstruction<Language>& _first
    ) D_NOEXCEPT
        : m_count(0)
    {
        m_names[0] = D_NULLPTR;
        add(_first);
    }

    /**
     * @brief One more preference, after those before it; none past Capacity.
     *
     * @param[in] _construction  the construction.
     * @return *this.
     */
    DPreferences&
    add(
        const DConstruction<Language>& _construction
    ) D_NOEXCEPT
    {
        // a construction, while there is room
        if (m_count < Capacity)
        {
            m_names[m_count++] = _construction.name;
            m_names[m_count]   = D_NULLPTR;
        }

        return *this;
    }

    /**
     * @brief How many preferences it holds.
     *
     * @return the count, at most Capacity.
     */
    std::size_t count() const D_NOEXCEPT
    {
        return m_count;
    }

    /**
     * @brief The constructions' names, as dj_desc_style's prefer takes them.
     *
     * @return the names, NULL-ended; they last as long as the object.
     */
    const char* const* names() const D_NOEXCEPT
    {
        return m_names;
    }

private:
    const char* m_names[Capacity + 1u];
    std::size_t m_count;
};


//==============================================================================
// 2.  STYLES
//==============================================================================

// 2.1    DStyle
//------------------------------------------------------------------------------
// DStyle
//   class: a style, its C struct held by value. The default is
// d_desc_style_init's: plain, the serial comma, counts in words up to
// nine, values in digits, digits grouped from 10,000, no echo.
class DStyle
{
public:
    /**
     * @brief The default style, d_desc_style_init's.
     */
    DStyle() D_NOEXCEPT
        : m_style()
    {
        ::d_desc_style_init(&m_style);
    }

    /**
     * @brief A copy of a C style.
     *
     * @param[in] _style  the style.
     */
    explicit
    DStyle(
        const ::dj_desc_style& _style
    ) D_NOEXCEPT
        : m_style(_style)
    {}

    /**
     * @brief Sets the tone (d_desc_style_tone).
     *
     * @param[in] _tone  the tone.
     * @return *this.
     */
    DStyle&
    tone(
        DTone::value _tone
    ) D_NOEXCEPT
    {
        ::d_desc_style_tone(&m_style,
                            static_cast<unsigned>(_tone));

        return *this;
    }

    /**
     * @brief Sets how counts are written ("two numbers").
     *
     * @param[in] _mode        how, DNumbers.
     * @param[in] _words_upto  the bound DNumbers::upto writes words up to; 9 by
     *                         default.
     * @return *this.
     */
    DStyle&
    counts(
        DNumbers::value _mode,
        int64_t         _words_upto = 9
    ) D_NOEXCEPT
    {
        ::d_desc_style_numbers(&m_style,
                               static_cast<unsigned>(_mode),
                               _words_upto);

        return *this;
    }

    /**
     * @brief Sets how values are written ("push 3").
     *
     * @param[in] _mode        how, DNumbers.
     * @param[in] _words_upto  the bound DNumbers::upto writes words up to; 9 by
     *                         default.
     * @return *this.
     */
    DStyle&
    values(
        DNumbers::value _mode,
        int64_t         _words_upto = 9
    ) D_NOEXCEPT
    {
        m_style.values      = static_cast<uint8_t>(_mode);
        m_style.values_upto = _words_upto;

        return *this;
    }

    /**
     * @brief Sets the serial comma on or off.
     *
     * @param[in] _on  true for on.
     * @return *this.
     */
    DStyle&
    serial(
        bool _on
    ) D_NOEXCEPT
    {
        m_style.serial = _on ? D_DESC_SERIAL_ON : D_DESC_SERIAL_OFF;

        return *this;
    }

    /**
     * @brief Sets digit grouping.
     *
     * @param[in] _from  0 for none, 1 from 1,000, 2 from 10,000.
     * @return *this.
     */
    DStyle&
    group(
        unsigned _from
    ) D_NOEXCEPT
    {
        m_style.group = static_cast<uint8_t>(_from);

        return *this;
    }

    /**
     * @brief Sets whether run's replies echo the conversation.
     *
     * @param[in] _on  true to echo.
     * @return *this.
     */
    DStyle&
    echo(
        bool _on
    ) D_NOEXCEPT
    {
        m_style.echo = _on ? 1u : 0u;

        return *this;
    }

    /**
     * @brief Sets how a sum is said.
     *
     * @param[in] _how  how, DSums.
     * @return *this.
     */
    DStyle&
    sums(
        DSums::value _how
    ) D_NOEXCEPT
    {
        m_style.sums = static_cast<uint8_t>(_how);

        return *this;
    }

    /**
     * @brief Sets which spelling is written where the language has two
     *        (DS115 C, DS173 A): its own, or its other: -ize where it writes
     *        -ise, French's y where it writes i.
     *
     * @param[in] _which  which, DSpelling.
     * @return *this.
     */
    DStyle&
    spelling(
        DSpelling::value _which
    ) D_NOEXCEPT
    {
        m_style.spelling = static_cast<uint8_t>(_which);

        return *this;
    }

    /**
     * @brief Sets how a group's reply names its receiver among others of its
     *        kind (DS139 C): by its name, else its place; or by its place.
     *
     * @param[in] _how  how, DNamed.
     * @return *this.
     */
    DStyle&
    named(
        DNamed::value _how
    ) D_NOEXCEPT
    {
        m_style.named = static_cast<uint8_t>(_how);

        return *this;
    }

    /**
     * @brief Sets how a command addresses the one told (DS123 B): formally,
     *        familiarly, or in the infinitive.
     *
     * @param[in] _how  how, DAddress.
     * @return *this.
     */
    DStyle&
    address(
        DAddress::value _how
    ) D_NOEXCEPT
    {
        m_style.address = static_cast<uint8_t>(_how);

        return *this;
    }

    /**
     * @brief Sets how a question asks (DS123 B): marked, or inverted.
     *
     * @param[in] _how  how, DAsking.
     * @return *this.
     */
    DStyle&
    asking(
        DAsking::value _how
    ) D_NOEXCEPT
    {
        m_style.asking = static_cast<uint8_t>(_how);

        return *this;
    }

    /**
     * @brief Sets the folds writing leaves out (DS137 C), so a fact is said
     *        as a variant: "container.stack:holds.there" says "there are
     *        three numbers on the stack"; "*" leaves out every fold.
     *
     * @param[in] _names  the folds' names, NULL-ended; NULL none. They must
     *                    outlive the style's use.
     * @return *this.
     */
    DStyle&
    unfold(
        const char* const* _names
    ) D_NOEXCEPT
    {
        m_style.unfold = _names;

        return *this;
    }

    /**
     * @brief Sets the constructions preferred where they can say a meaning.
     *
     * @param[in] _preferences  the preferences; they must outlive the style's
     *                          use.
     * @return *this.
     */
    template<typename Language,
             std::size_t Capacity>
    DStyle&
    prefer(
        const DPreferences<Language, Capacity>& _preferences
    ) D_NOEXCEPT
    {
        m_style.prefer = _preferences.names();

        return *this;
    }

    /**
     * @brief Makes the style follow evidence now (a report's seen, or the
     *        session's heard), as d_desc_style_echo does.
     *
     * @param[in] _seen  the evidence; it must outlive the style's use.
     * @return *this.
     */
    DStyle&
    follow(
        const ::dj_desc_evidence& _seen
    ) D_NOEXCEPT
    {
        ::d_desc_style_echo(&m_style,
                            &_seen);

        return *this;
    }

    /**
     * @brief The C style it holds.
     *
     * @return the style.
     */
    ::dj_desc_style& core() D_NOEXCEPT
    {
        return m_style;
    }

    /**
     * @brief The C style it holds.
     *
     * @return the style.
     */
    const ::dj_desc_style& core() const D_NOEXCEPT
    {
        return m_style;
    }

private:
    ::dj_desc_style m_style;
};

// a style is its C struct, and no more
D_STATIC_ASSERT(sizeof(DStyle) == sizeof(::dj_desc_style),
                "DStyle holds a dj_desc_style and nothing else");

NS_END  // desc
NS_END  // djinterp


#endif  // DJINTERP_DESC_STYLE_HPP
