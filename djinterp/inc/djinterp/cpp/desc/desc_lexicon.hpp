/*******************************************************************************
* djinterp [desc]                                               desc_lexicon.hpp
*
*   desc's lexicons in C++: DLexicon, which owns one; DEntry, a view of one
* of its words; and DSource, words a lexicon reads live from something else.
*
*   A lexicon belongs to one language, whose rules make the forms its entries
* do not list. DLexicon loads .lex text, merges and splits by domain, finds,
* writes and hashes, each by forwarding to desc_lexicon.h. A session reads
* through the lexicons it is given (DSessionView::use), which must outlive it.
* A lexicon and a source are DObjects; an entry is a value, a view of C data.
*
*   A DSource is a lexicon's live words: a derived class gives its entries as
* they stand, and the lexicon reads them in every way it reads its own (as
* words, found, counted, suggested), with no copy to keep in step.
*
* HOW TO USE
* ----------
*   DLexicon words(english(), "stack"); words.load(text, &why);
* session.use(words). words.find("push", D_DESC_CATEGORY_VERB).form(
* D_DESC_WORD_FORM_PAST) is "pushed", and its frames() what it takes, as its
* lexicon line's frame= fields say (DS26 A); refuses() the phrases any verb
* may take that it does not (DS37 A), and to() the word it says before its
* infinitive (DS164 A), se() whether it is said with its subject's own
* pronoun (DS170 A), and obj() whether its object, with an infinitive, is
* one given to (DS168 A). other_form() is a form's other spelling, where its
* language spells it two ways: French's payer's je, "paye", where form()
* is "paie" (DS173 A).
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. C++98 or later; a DLexicon moves from
* C++11 and copies at no level.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/desc/desc_lexicon.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ENTRIES
    -------
    1.  DEntry
2.  LEXICONS
    --------
    1.  DPolicy
    2.  DLexicon
3.  LIVE WORDS
    ----------
    1.  DSource
    2.  d_internal_desc_cpp_source_entry (internal)
*/

#ifndef DJINTERP_DESC_LEXICON_HPP
#define DJINTERP_DESC_LEXICON_HPP 1

// std
#include <cstddef>  // std::size_t
#include <cstring>  // std::strchr
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "./desc_common.hpp"      // NS_DESC, whole_text
#include "./desc_object.hpp"      // DObject
#include "./desc_language.hpp"    // DLanguage
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // uint64_t


NS_DJINTERP
NS_DESC

// forward declarations
class DSource;


//==============================================================================
// 1.  ENTRIES
//==============================================================================

NS_INTERNAL

    // write_form
    //   struct: d_desc_lexicon_form, or d_desc_lexicon_form_other, as
    // whole_text calls a writer.
    struct write_form
    {
        /**
         * @brief Writes the entry's form: d_desc_lexicon_form; or its other
         *        spelling, d_desc_lexicon_form_other (DS173 A).
         *
         * @param[out] _out       the buffer; cut to _capacity.
         * @param[in]  _capacity  its size, in bytes.
         * @return the length the whole text has, cut or not.
         */
        std::size_t
        operator()(
            char*       _out,
            std::size_t _capacity
        ) const
        {
            return (other) ? ::d_desc_lexicon_form_other(lexicon,
                                                         entry,
                                                         form,
                                                         _out,
                                                         _capacity)
                           : ::d_desc_lexicon_form(lexicon,
                                                   entry,
                                                   form,
                                                   _out,
                                                   _capacity);
        }

        const ::dj_desc_lexicon*   lexicon;
        const ::dj_desc_entry*     entry;
        unsigned                   form;
        int                        other;  // 1: its other spelling
    };

    // write_lexicon
    //   struct: d_desc_lexicon_write, as whole_text calls a writer.
    struct write_lexicon
    {
        /**
         * @brief Writes the lexicon as text: d_desc_lexicon_write.
         *
         * @param[out] _out       the buffer; cut to _capacity.
         * @param[in]  _capacity  its size, in bytes.
         * @return the length the whole text has, cut or not.
         */
        std::size_t
        operator()(
            char*       _out,
            std::size_t _capacity
        ) const
        {
            return ::d_desc_lexicon_write(lexicon,
                                          _out,
                                          _capacity);
        }

        const ::dj_desc_lexicon* lexicon;
    };

    /**
     * @brief A C text, or "" for none.
     *
     * @param[in] _text  the text; may be NULL.
     * @return the text as a string; "" for NULL.
     */
    inline std::string
    or_empty(
        const char* _text
    )
    {
        return std::string((_text != D_NULLPTR) ? _text : "");
    }

NS_END  // internal

// 1.1    DEntry
//------------------------------------------------------------------------------
// DEntry
//   class: a view of a word in its lexicon, valid while the lexicon lasts
// and the word is not replaced. An empty DEntry is a word not found.
class DEntry
{
public:
    /**
     * @brief An empty entry: a word not found.
     */
    DEntry() D_NOEXCEPT
        : m_lexicon(D_NULLPTR),
          m_entry(D_NULLPTR)
    {}

    /**
     * @brief A word in its lexicon.
     *
     * @param[in] _lexicon  the lexicon.
     * @param[in] _entry    the word; NULL for an empty entry.
     */
    DEntry(
        const ::dj_desc_lexicon* _lexicon,
        const ::dj_desc_entry*   _entry
    ) D_NOEXCEPT
        : m_lexicon(_lexicon),
          m_entry(_entry)
    {}

    /**
     * @brief Whether there is a word.
     *
     * @return true when the entry is not empty.
     */
    bool valid() const D_NOEXCEPT
    {
        return (m_entry != D_NULLPTR);
    }

    /**
     * @brief The word's lemma.
     *
     * @return the lemma; "" where it has none.
     */
    std::string
    lemma() const
    {
        return internal::or_empty(valid() ? m_entry->lemma : D_NULLPTR);
    }

    /**
     * @brief The word's sense.
     *
     * @return the sense; "" where it has none.
     */
    std::string
    sense() const
    {
        return internal::or_empty(valid() ? m_entry->sense : D_NULLPTR);
    }

    /**
     * @brief The word's domain.
     *
     * @return the domain; "" where it has none.
     */
    std::string
    domain() const
    {
        return internal::or_empty(valid() ? m_entry->domain : D_NULLPTR);
    }

    /**
     * @brief The word's gloss.
     *
     * @return the gloss; "" where it has none.
     */
    std::string
    gloss() const
    {
        return internal::or_empty(valid() ? m_entry->gloss : D_NULLPTR);
    }

    /**
     * @brief A verb's frames, one string each as its lexicon line's frame=
     *        fields give them (DS26 A): "obj? onto>onto on>onto".
     *
     * @return the frames: an empty one where the verb takes nothing; none for a
     *         verb with none, or a word that is no verb.
     */
    std::vector<std::string>
    frames() const
    {
        std::vector<std::string> out;
        const char*              at = valid() ? m_entry->frames : D_NULLPTR;

        // each frame, between the bars
        while (at != D_NULLPTR)
        {
            const char* bar = std::strchr(at,
                                          '|');

            out.push_back( (bar != D_NULLPTR) ? std::string(at,
                                                            bar)
                                              : std::string(at) );
            at = (bar != D_NULLPTR) ? bar + 1 : D_NULLPTR;
        }

        return out;
    }

    /**
     * @brief The phrases any verb may take that this verb does not, by their
     *        prepositions, as its lexicon line's refuses= gives them (DS37 A):
     *        "at", "during".
     *
     * @return the prepositions; none for a verb with none, or a word that is no
     *         verb.
     */
    std::vector<std::string>
    refuses() const
    {
        std::vector<std::string> out;
        const char*              at = valid() ? m_entry->refuses : D_NULLPTR;

        // each preposition, between the spaces
        while ( (at != D_NULLPTR) &&
                (*at != '\0') )
        {
            const char* space = std::strchr(at,
                                            ' ');

            out.push_back( (space != D_NULLPTR) ? std::string(at,
                                                              space)
                                                : std::string(at) );
            at = (space != D_NULLPTR) ? space + 1 : D_NULLPTR;
        }

        return out;
    }

    /**
     * @brief A verb's word said before its infinitive, as its lexicon line's
     *        to= gives it (DS164 A): French's "de" for essayer.
     *
     * @return the word; "" where it says none, a bare infinitive, or for a
     *         word that is no verb.
     */
    std::string
    to() const
    {
        return internal::or_empty(valid() ? m_entry->to : D_NULLPTR);
    }

    /**
     * @brief Whether a verb is said with its subject's own pronoun, as its
     *        lexicon line's se= gives it (DS170 A): French's rappeler,
     *        "vous vous rappelez".
     *
     * @return D_DESC_SE_YES, always; D_DESC_SE_INTR, where it has no object;
     *         D_DESC_SE_NONE, never, and for an empty entry.
     */
    unsigned
    se() const D_NOEXCEPT
    {
        return valid() ? static_cast<unsigned>(m_entry->se)
                       : static_cast<unsigned>(D_DESC_SE_NONE);
    }

    /**
     * @brief Whether a verb's object, where it has an infinitive too, is one
     *        given to, as its lexicon line's obj= gives it (DS168 A):
     *        French's permettre, "vous lui permettez d'empiler 5".
     *
     * @return D_DESC_OBJ_TO where it is; D_DESC_OBJ_DIRECT where its object
     *         is its object, and for an empty entry.
     */
    unsigned
    obj() const D_NOEXCEPT
    {
        return valid() ? static_cast<unsigned>(m_entry->obj)
                       : static_cast<unsigned>(D_DESC_OBJ_DIRECT);
    }

    /**
     * @brief The word's category.
     *
     * @return D_DESC_CATEGORY_*; 0 for an empty entry.
     */
    unsigned
    category() const D_NOEXCEPT
    {
        return valid() ? m_entry->category : 0u;
    }

    /**
     * @brief The word's flags.
     *
     * @return D_DESC_FLAG_*; 0 for an empty entry.
     */
    unsigned
    flags() const D_NOEXCEPT
    {
        return valid() ? m_entry->flags : 0u;
    }

    /**
     * @brief How common the word is.
     *
     * @return its rank; 0 for an empty entry.
     */
    unsigned long
    rank() const D_NOEXCEPT
    {
        return valid() ? static_cast<unsigned long>(m_entry->rank) : 0ul;
    }

    /**
     * @brief One of the word's forms, as listed or by its language's rules.
     *
     * @param[in] _form  the form, D_DESC_WORD_FORM_*.
     * @return the form; "" where it has no such form.
     */
    std::string
    form(
        unsigned _form
    ) const
    {
        internal::write_form writer = { m_lexicon, m_entry, _form, 0 };

        return valid() ? internal::whole_text(writer) : std::string();
    }

    /**
     * @brief One of the word's forms in its language's other spelling, where
     *        the language spells it two ways (DS173 A): French's payer's je,
     *        "paye", where form() is "paie".
     *
     * @param[in] _form  the form, D_DESC_WORD_FORM_*.
     * @return the form; "" where it is spelled one way, or has no such form.
     */
    std::string
    other_form(
        unsigned _form
    ) const
    {
        internal::write_form writer = { m_lexicon, m_entry, _form, 1 };

        return valid() ? internal::whole_text(writer) : std::string();
    }

    /**
     * @brief The C entry.
     *
     * @return the entry; NULL for an empty one.
     */
    const ::dj_desc_entry* core() const D_NOEXCEPT
    {
        return m_entry;
    }

private:
    const ::dj_desc_lexicon*   m_lexicon;
    const ::dj_desc_entry*     m_entry;
};


//==============================================================================
// 2.  LEXICONS
//==============================================================================

// 2.1    DPolicy
//------------------------------------------------------------------------------
// DPolicy
//   struct: what an add or a merge does with a word a lexicon already has,
// desc_lexicon.h's D_DESC_POLICY_* by name.
struct DPolicy
{
    enum value
    {
        keep    = D_DESC_POLICY_KEEP,
        replace = D_DESC_POLICY_REPLACE,
        refuse  = D_DESC_POLICY_REFUSE,
        sense   = D_DESC_POLICY_SENSE
    };
};

// 2.2    DLexicon
//------------------------------------------------------------------------------
// DLexicon
//   class: a lexicon, which it owns and frees. One that could not be made
// (no memory) is not open, and every operation on it fails or finds nothing.
class DLexicon : public DObject
{
    /**
     * @brief The class's DMeta (static_meta), and the object's (meta): what
     *        D_DESC_OBJECT declares.
     *
     * @return the DMeta.
     */
    D_DESC_OBJECT(DLexicon, DObject)

public:
    /**
     * @brief An empty lexicon of a C language, by name; not open when there was
     *        no memory.
     *
     * @param[in] _language  the language; it must outlive the lexicon.
     * @param[in] _name      the lexicon's name.
     */
    DLexicon(
        const ::dj_desc_language& _language,
        const char*               _name
    ) D_NOEXCEPT
        : DObject(),
          m_lexicon(::d_desc_lexicon_new(&_language, _name))
    {}

    /**
     * @brief An empty lexicon of a language object, by name; not open when
     *        there was no memory.
     *
     * @param[in] _language  the language; it must outlive the lexicon.
     * @param[in] _name      the lexicon's name.
     */
    DLexicon(
        const DLanguage& _language,
        const char*      _name
    ) D_NOEXCEPT
        : DObject(),
          m_lexicon(::d_desc_lexicon_new(&_language.core(), _name))
    {}

    /**
     * @brief Frees the lexicon (d_desc_lexicon_free).
     */
    ~DLexicon()
    {
        ::d_desc_lexicon_free(m_lexicon);
    }

#if (D_MOVE_ENABLED == 1)
    /**
     * @brief Takes _other's lexicon; _other is left not open.
     *
     * @param[in,out] _other  the lexicon to take.
     */
    DLexicon(
        DLexicon&& _other
    ) D_NOEXCEPT
        : DObject(),
          m_lexicon(_other.m_lexicon)
    {
        _other.m_lexicon = D_NULLPTR;
    }

    /**
     * @brief Frees this lexicon and takes _other's; _other is left not open.
     *
     * @param[in,out] _other  the lexicon to take.
     * @return *this.
     */
    DLexicon&
    operator=(
        DLexicon&& _other
    ) D_NOEXCEPT
    {
        // not itself: its lexicon freed, the other's taken
        if (this != &_other)
        {
            ::d_desc_lexicon_free(m_lexicon);
            m_lexicon        = _other.m_lexicon;
            _other.m_lexicon = D_NULLPTR;
        }

        return *this;
    }

    /**
     * @brief Whether the lexicon is open (is_open).
     *
     * @return true when it is open.
     */
    explicit operator bool() const D_NOEXCEPT
    {
        return is_open();
    }

#endif  // D_MOVE_ENABLED

    /**
     * @brief Whether the lexicon could be made.
     *
     * @return true when it is open.
     */
    bool is_open() const D_NOEXCEPT
    {
        return (m_lexicon != D_NULLPTR);
    }

    /**
     * @brief Adds a .lex text's words.
     *
     * @param[in]  _text  the text.
     * @param[out] _why   where given, what is wrong with the first bad line; ""
     *                    when none is.
     * @return 0; else the first bad line's number.
     */
    int
    load(
        const std::string& _text,
        std::string*       _why = D_NULLPTR
    )
    {
        char      why[256] = { 0 };
        const int line     = ::d_desc_lexicon_load(m_lexicon,
                                                   _text.data(),
                                                   _text.size(),
                                                   why,
                                                   sizeof(why));

        // why, where asked
        if (_why != D_NULLPTR)
        {
            *_why = why;
        }

        return line;
    }

    /**
     * @brief Adds a copy of a word.
     *
     * @param[in] _entry   the word.
     * @param[in] _policy  what to do with a word the lexicon has.
     * @return 0 added; 1 kept out by the policy; -1 for a bad word or no
     *         memory.
     */
    int
    add(
        const ::dj_desc_entry& _entry,
        DPolicy::value         _policy = DPolicy::keep
    ) D_NOEXCEPT
    {
        return ::d_desc_lexicon_add(m_lexicon,
                                    &_entry,
                                    static_cast<unsigned>(_policy));
    }

    /**
     * @brief Adds every word of another lexicon, under a policy.
     *
     * @param[in] _from    the other lexicon.
     * @param[in] _policy  what to do with a word this lexicon has.
     * @return the number kept out; -1 for a lexicon not open, lexicons of two
     *         languages, or no memory.
     */
    int
    merge(
        const DLexicon& _from,
        DPolicy::value  _policy = DPolicy::keep
    ) D_NOEXCEPT
    {
        return ::d_desc_lexicon_merge(m_lexicon,
                                      _from.m_lexicon,
                                      static_cast<unsigned>(_policy));
    }

    /**
     * @brief Adds every word of another lexicon whose domain is _domain or
     *        within it ("math" holds "math.solids").
     *
     * @param[in] _from    the other lexicon.
     * @param[in] _domain  the domain; NULL for the core's words alone.
     * @return the number added; -1 for a lexicon not open, lexicons of two
     *         languages, or no memory.
     */
    int
    split(
        const DLexicon& _from,
        const char*     _domain
    ) D_NOEXCEPT
    {
        return ::d_desc_lexicon_split(m_lexicon,
                                      _from.m_lexicon,
                                      _domain);
    }

    /**
     * @brief How many words the lexicon holds.
     *
     * @return the count.
     */
    std::size_t
    count() const D_NOEXCEPT
    {
        return ::d_desc_lexicon_count(m_lexicon);
    }

    /**
     * @brief The lexicon's name.
     *
     * @return the name.
     */
    std::string
    name() const
    {
        return internal::or_empty(::d_desc_lexicon_name(m_lexicon));
    }

    /**
     * @brief A word by its index.
     *
     * @param[in] _index  the index, from 0.
     * @return the word; empty past the last.
     */
    DEntry
    entry(
        std::size_t _index
    ) const D_NOEXCEPT
    {
        return DEntry(m_lexicon,
                      ::d_desc_lexicon_entry(m_lexicon,
                                             _index));
    }

    /**
     * @brief The word with a lemma and a category.
     *
     * @param[in] _lemma     the lemma.
     * @param[in] _category  the category, D_DESC_CATEGORY_*; 0 for any.
     * @return the word; empty when there is none.
     */
    DEntry
    find(
        const char* _lemma,
        unsigned    _category = 0u
    ) const D_NOEXCEPT
    {
        return DEntry(m_lexicon,
                      ::d_desc_lexicon_find(m_lexicon,
                                            _lemma,
                                            _category));
    }

    /**
     * @brief The lexicon as .lex text, its lines sorted, so that equal lexicons
     *        write equal texts.
     *
     * @return the text.
     */
    std::string
    write() const
    {
        internal::write_lexicon writer = { m_lexicon };

        return internal::whole_text(writer);
    }

    /**
     * @brief FNV-1a 64 of the lexicon's text (write).
     *
     * @return the hash.
     */
    uint64_t
    hash() const D_NOEXCEPT
    {
        return ::d_desc_lexicon_hash(m_lexicon);
    }

    /**
     * @brief Has the lexicon read a source's live words after its own (section
     *        3).
     *
     * @param[in] _source  the source; it must outlive the lexicon's use of it.
     */
    inline
    void
    source(
        const DSource& _source
    ) D_NOEXCEPT;

    /**
     * @brief Has the lexicon read its own words alone.
     */
    void
    no_source() D_NOEXCEPT
    {
        ::d_desc_lexicon_source(m_lexicon,
                                D_NULLPTR);

        return;
    }

    /**
     * @brief The lexicon in words: its class's name and its own.
     *
     * @return "DLexicon words".
     */
    std::string
    summary() const D_OVERRIDE
    {
        return std::string(class_name()) + " " + name();
    }

    /**
     * @brief The C lexicon.
     *
     * @return the lexicon; NULL when it is not open.
     */
    ::dj_desc_lexicon* core() D_NOEXCEPT
    {
        return m_lexicon;
    }

    /**
     * @brief The C lexicon.
     *
     * @return the lexicon; NULL when it is not open.
     */
    const ::dj_desc_lexicon* core() const D_NOEXCEPT
    {
        return m_lexicon;
    }

private:
    D_DELETED_FN(DLexicon(const DLexicon&))
    D_DELETED_FN(DLexicon& operator=(const DLexicon&))

    ::dj_desc_lexicon* m_lexicon;
};


//==============================================================================
// 3.  LIVE WORDS
//==============================================================================

NS_INTERNAL

    extern "C"
    {
        /**
         * @brief DSource::entry, as dj_desc_source's entry; declared here for
         *        DSource's constructor, defined in 3.2.
         *
         * @param[out] _context  the source, a DSource.
         * @param[in]  _index    the index, from 0.
         * @return the entry; NULL past the last.
         */
        inline const ::dj_desc_entry*
        d_internal_desc_cpp_source_entry(
            void*       _context,
            std::size_t _index
        );
    }

NS_END  // internal

// 3.1    DSource
//------------------------------------------------------------------------------
// DSource
//   class: words a lexicon reads from something as it stands - a module's
// names, a folder's files - as dj_desc_source. A derived class gives its
// entries by index (NULL past the last); each lasts until it next changes,
// and is its own to keep. Not copied: the C source points at it.
class DSource : public DObject
{
    /**
     * @brief The class's DMeta (static_meta), and the object's (meta): what
     *        D_DESC_OBJECT declares.
     *
     * @return the DMeta.
     */
    D_DESC_OBJECT(DSource, DObject)

public:
    /**
     * @brief A source whose C source calls this object's entry.
     */
    DSource() D_NOEXCEPT
        : DObject(),
          m_source()
    {
        m_source.object.meta = &::dj_desc_source_meta;
        m_source.context     = this;
        m_source.entry       = &internal::d_internal_desc_cpp_source_entry;
    }

    /**
     * @brief Frees what a derived class holds.
     */
    virtual ~DSource()
    {}

    /**
     * @brief The source's entry at an index.
     *
     * @param[in] _index  the index, from 0.
     * @return the entry, which lasts until the source next changes; NULL past
     *         its last.
     */
    virtual const ::dj_desc_entry* entry(
        std::size_t _index
    ) const = 0;

    /**
     * @brief The C source, which a lexicon reads.
     *
     * @return the source.
     */
    const ::dj_desc_source& core() const D_NOEXCEPT
    {
        return m_source;
    }

private:
    ::dj_desc_source m_source;
};

inline void
DLexicon::source(
    const DSource& _source
) D_NOEXCEPT
{
    ::d_desc_lexicon_source(m_lexicon,
                            &_source.core());

    return;
}

// 3.2    d_internal_desc_cpp_source_entry (internal)
//------------------------------------------------------------------------------
NS_INTERNAL

    extern "C"
    {
        // d_internal_desc_cpp_source_entry
        //   function: a DSource as a C source; an exception it throws is no
        // entry.
        inline const ::dj_desc_entry*
        d_internal_desc_cpp_source_entry(
            void*       _context,
            std::size_t _index
        )
        {
#if D_ENV_CPP98_HAS_EXCEPTION
            try
            {
                return static_cast<const DSource*>(_context)->entry(_index);
            }
            catch (...)
            {
                return D_NULLPTR;
            }
#else
            return static_cast<const DSource*>(_context)->entry(_index);
#endif  // D_ENV_CPP98_HAS_EXCEPTION
        }
    }

NS_END  // internal

NS_END  // desc
NS_END  // djinterp


#endif  // DJINTERP_DESC_LEXICON_HPP
