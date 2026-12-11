/*******************************************************************************
* djinterp [cpp][desc]                                          desc_lexicon.hpp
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
* may take that it does not (DS37 A).
*
* OPTIONS
* -------
*   None.
*
* CONFIGURATION
* -------------
*   None of its own. C++98 or later; a DLexicon moves from C++11 and copies at
* no level.
*
*
* path:      /inc/djinterp/cpp/desc/desc_lexicon.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.11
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
#include <cstring>  // std::strchr
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "./desc_common.hpp"      // NS_DESC, whole_text
#include "./desc_object.hpp"      // DObject
#include "./desc_language.hpp"    // DLanguage


NS_DJINTERP
NS_DESC


//==============================================================================
// 1.  ENTRIES
//==============================================================================

NS_INTERNAL

    // write_form
    //   struct: d_desc_lexicon_form, as whole_text calls a writer.
    struct write_form
    {
        const ::dj_desc_lexicon*   lexicon;
        const ::dj_desc_entry*     entry;
        unsigned                   form;

        std::size_t
        operator()(
            char*       _out,
            std::size_t _capacity
        ) const
        {
            return ::d_desc_lexicon_form(lexicon,
                                         entry,
                                         form,
                                         _out,
                                         _capacity);
        }
    };

    // write_lexicon
    //   struct: d_desc_lexicon_write, as whole_text calls a writer.
    struct write_lexicon
    {
        const ::dj_desc_lexicon* lexicon;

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
    };

    // or_empty
    //   function: a C text, or "" for none.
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
    DEntry() D_NOEXCEPT
        : m_lexicon(D_NULLPTR),
          m_entry(D_NULLPTR)
    {}

    DEntry(
        const ::dj_desc_lexicon* _lexicon,
        const ::dj_desc_entry*   _entry
    ) D_NOEXCEPT
        : m_lexicon(_lexicon),
          m_entry(_entry)
    {}

    bool valid() const D_NOEXCEPT
    {
        return (m_entry != D_NULLPTR);
    }

    // lemma, sense, domain, gloss
    //   functions: the word's texts ("" where it has none).
    std::string
    lemma() const
    {
        return internal::or_empty(valid() ? m_entry->lemma : D_NULLPTR);
    }

    std::string
    sense() const
    {
        return internal::or_empty(valid() ? m_entry->sense : D_NULLPTR);
    }

    std::string
    domain() const
    {
        return internal::or_empty(valid() ? m_entry->domain : D_NULLPTR);
    }

    std::string
    gloss() const
    {
        return internal::or_empty(valid() ? m_entry->gloss : D_NULLPTR);
    }

    // frames
    //   function: a verb's frames, one string each as its lexicon line's
    // frame= fields give them (DS26 A): "obj? onto>onto on>onto"; an empty
    // one where the verb takes nothing; none for a verb with none, or a word
    // that is no verb.
    std::vector<std::string>
    frames() const
    {
        std::vector<std::string> out;
        const char*              at = valid() ? m_entry->frames : D_NULLPTR;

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

    // refuses
    //   function: the phrases any verb may take that this verb does not, by
    // their prepositions, as its lexicon line's refuses= gives them (DS37 A):
    // "at", "during"; none for a verb with none, or a word that is no verb.
    std::vector<std::string>
    refuses() const
    {
        std::vector<std::string> out;
        const char*              at = valid() ? m_entry->refuses : D_NULLPTR;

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

    // category, flags, rank
    //   functions: D_DESC_CATEGORY_*, D_DESC_FLAG_*, and how common it
    // is (0 for an empty entry).
    unsigned
    category() const D_NOEXCEPT
    {
        return valid() ? m_entry->category : 0u;
    }

    unsigned
    flags() const D_NOEXCEPT
    {
        return valid() ? m_entry->flags : 0u;
    }

    unsigned long
    rank() const D_NOEXCEPT
    {
        return valid() ? static_cast<unsigned long>(m_entry->rank) : 0ul;
    }

    // form
    //   function: one of the word's forms (D_DESC_WORD_FORM_*), as listed or by
    // its language's rules; "" where it has no such form.
    std::string
    form(
        unsigned _form
    ) const
    {
        internal::write_form writer = { m_lexicon, m_entry, _form };

        return valid() ? internal::whole_text(writer) : std::string();
    }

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
        refuse  = D_DESC_POLICY_REFUSE
    };
};

// 2.2    DLexicon
//------------------------------------------------------------------------------
// DLexicon
//   class: a lexicon, which it owns and frees. One that could not be made
// (no memory) is not open, and every operation on it fails or finds nothing.
class DSource;

class DLexicon : public DObject
{
    D_DESC_OBJECT(DLexicon, DObject)

public:
    // an empty lexicon of a language, by name
    DLexicon(
        const ::dj_desc_language& _language,
        const char*               _name
    ) D_NOEXCEPT
        : DObject(),
          m_lexicon(::d_desc_lexicon_new(&_language, _name))
    {}

    DLexicon(
        const DLanguage& _language,
        const char*      _name
    ) D_NOEXCEPT
        : DObject(),
          m_lexicon(::d_desc_lexicon_new(&_language.core(), _name))
    {}

    ~DLexicon()
    {
        ::d_desc_lexicon_free(m_lexicon);
    }

#if (D_MOVE_ENABLED == 1)
    DLexicon(
        DLexicon&& _other
    ) D_NOEXCEPT
        : DObject(),
          m_lexicon(_other.m_lexicon)
    {
        _other.m_lexicon = D_NULLPTR;
    }

    DLexicon&
    operator=(
        DLexicon&& _other
    ) D_NOEXCEPT
    {
        if (this != &_other)
        {
            ::d_desc_lexicon_free(m_lexicon);
            m_lexicon        = _other.m_lexicon;
            _other.m_lexicon = D_NULLPTR;
        }

        return *this;
    }

    explicit operator bool() const D_NOEXCEPT
    {
        return is_open();
    }

#endif  // D_MOVE_ENABLED

    bool is_open() const D_NOEXCEPT
    {
        return (m_lexicon != D_NULLPTR);
    }

    // load
    //   function: adds a .lex text's words. Returns 0, or the first bad
    // line's number, with what is wrong in *_why when it is given.
    int
    load(
        const std::string& _text,
        std::string*       _why = D_NULLPTR
    )
    {
        char why[256];
        int  line;

        why[0] = '\0';
        line   = ::d_desc_lexicon_load(m_lexicon,
                                       _text.data(),
                                       _text.size(),
                                       why,
                                       sizeof(why));

        if (_why != D_NULLPTR)
        {
            *_why = why;
        }

        return line;
    }

    // add
    //   function: adds a copy of a word. 0 added, 1 kept out by the policy,
    // -1 a bad word or no memory.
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

    // merge, split
    //   functions: adds every word of another lexicon under the policy (the
    // number kept out, or -1); adds every word of another whose domain is
    // _domain or within it ("math" holds "math.solids"), or the core's
    // alone for none (the number added, or -1).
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

    // count, name, entry, find
    //   functions: how many words; the lexicon's name; a word by index; and
    // the word with this lemma and category (0: any), each empty when there
    // is none.
    std::size_t
    count() const D_NOEXCEPT
    {
        return ::d_desc_lexicon_count(m_lexicon);
    }

    std::string
    name() const
    {
        return internal::or_empty(::d_desc_lexicon_name(m_lexicon));
    }

    DEntry
    entry(
        std::size_t _index
    ) const D_NOEXCEPT
    {
        return DEntry(m_lexicon,
                      ::d_desc_lexicon_entry(m_lexicon,
                                             _index));
    }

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

    // write, hash
    //   functions: the lexicon as .lex text, its lines sorted, so equal
    // lexicons write equal texts; and FNV-1a 64 of that text.
    std::string
    write() const
    {
        internal::write_lexicon writer = { m_lexicon };

        return internal::whole_text(writer);
    }

    uint64_t
    hash() const D_NOEXCEPT
    {
        return ::d_desc_lexicon_hash(m_lexicon);
    }

    // source
    //   function: has the lexicon read a source's live words after its own;
    // the source must outlive the lexicon's use of it (section 3).
    inline
    void
    source(
        const DSource& _source
    ) D_NOEXCEPT;

    void
    no_source() D_NOEXCEPT
    {
        ::d_desc_lexicon_source(m_lexicon,
                                D_NULLPTR);

        return;
    }

    std::string
    summary() const D_OVERRIDE
    {
        return std::string(class_name()) + " " + name();
    }

    ::dj_desc_lexicon* core() D_NOEXCEPT
    {
        return m_lexicon;
    }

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
        // d_internal_desc_cpp_source_entry
        //   function: declared here for DSource's constructor; defined in
        // 3.2.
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
    D_DESC_OBJECT(DSource, DObject)

public:
    DSource() D_NOEXCEPT
        : DObject(),
          m_source()
    {
        m_source.object.meta = &::dj_desc_source_meta;
        m_source.context     = this;
        m_source.entry       = &internal::d_internal_desc_cpp_source_entry;
    }

    virtual ~DSource()
    {}

    // entry
    //   function: the source's entry at an index, or NULL past its last.
    virtual const ::dj_desc_entry* entry(
        std::size_t _index
    ) const = 0;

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
