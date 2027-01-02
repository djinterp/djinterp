/*******************************************************************************
* djinterp [option]                                               option_env.hpp
*
*   option_env's C++ face: a frame of run-time variables as a C++ object.
* option_env.h is the machine: layered frames of declared variables, each
* bound from a source of known standing, read through the chain. This
* header lets C++ reach it without spelling the machine's calls.
* DOptionEnvView is any frame, C's or C++'s, borrowed: finding, typed reads,
* binding from text and from a source, the value in force as text, and "did
* you mean". DOptionEnv<...> is a frame and its storage in one object, a
* root or a child of another frame, which it lets go of when it goes.
* DOptionEnvOverride forces a variable from the override source for its own
* life - a test's, a scope's - and gives it back when it ends, the frame's
* earlier override binding restored.
*
*   Every member reports whether it succeeded, status() saying why not; none
* throws. A frame points into its storage, so DOptionEnv is not copied, and
* an override is not either. C++98 and up, on the option core's 64-bit
* floor (option_env.h).
*
* HOW TO USE
* ----------
*     djinterp::DOptionEnv<32, 8, 256> env;              // a root
*     env.declare_all(SCHEMA, 8);
*     env.load("width=80; color=never", D_OPTION_ENV_SOURCE_FILE);
*     const int64_t width = env.integer(env.find("width"));
*     {
*         djinterp::DOptionEnvOverride narrow(*env.get(), "width", "40");
*         run();                                         // width reads 40
*     }                                                  // and 80 again
*
* OPTIONS
* -------
*   The frame's variables are the program's: each declared by the caller,
* bound from its sources, as option_env.h describes.
*
* CONFIGURATION
* -------------
*   option_env.h's (cfg_option_env.h): the frame's room, its sources and
* its limits.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/option/option_env.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.04
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  A FRAME, BORROWED
    -----------------
    1.  DOptionEnvView
    2.  A frame, borrowed
         1.  DOptionEnvView
         2.  Construction
         3.  Finding
         4.  Reading
         5.  Binding
         6.  State
2.  A FRAME, OWNED
    --------------
    1.  DOptionEnv
    2.  A frame, owned
         1.  DOptionEnv
3.  A SCOPED OVERRIDE
    -----------------
    1.  DOptionEnvOverride
    2.  A scoped override
         1.  DOptionEnvOverride
*/

#ifndef DJINTERP_OPTION_ENV_HPP
#define DJINTERP_OPTION_ENV_HPP 1

// std
#include <cstddef>     // std::size_t
#include <cstring>     // std::strlen, std::memset
#include <functional>  // std::less
#include <string>      // std::string
// djinterp
#include "../djinterp.hpp"                 // framework root
#include "../../c/option/option_common.h"  // d_option_result_status
#include "../../c/option/option_env.h"     // the machine
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // int64_t, uint32_t;
                                                    // RE_STD_HAS_INT64

#if RE_STD_HAS_INT64


NS_DJINTERP


//==============================================================================
// 1.  A FRAME, BORROWED
//==============================================================================

// 1.1    DOptionEnvView
//------------------------------------------------------------------------------
// 1.2    A frame, borrowed
//------------------------------------------------------------------------------
// 1.2.1
// DOptionEnvView
//   class: a frame the caller keeps - C's, a registry's, a printer's - as a
// C++ object. Copied freely: it is the frame's address and the status of the
// last binding made through it. A variable is named by its id, from find(),
// and read in a scope, the global one unless one is given.
class DOptionEnvView
{
public:
    // 1.2.2
    // Construction
    /**
     * @brief A view of a frame.
     *
     * @param[in,out] _env  the frame; borrowed, so it must outlive the view.
     */
    explicit
    DOptionEnvView(
        struct dj_option_env* _env
    )
        : m_env(_env),
          m_status(static_cast<int32_t>(D_OPTION_STATUS_OK))
    {}

    /**
     * @brief The frame, for option_env.h's whole interface.
     *
     * @return the frame.
     */
    D_NODISCARD
    struct dj_option_env* get() const
    {
        return m_env;
    }

    // 1.2.3
    // Finding
    /**
     * @brief A variable's id from its name or alias.
     *
     * @param[in] _name  the name.
     * @return the id, or D_OPTION_ENV_NONE for a name nothing has.
     */
    D_NODISCARD
    uint32_t find(
        const char* _name
    ) const
    {
        return (_name != D_NULLPTR) ? m_find_n(_name,
                                               std::strlen(_name))
                                    : D_OPTION_ENV_NONE;
    }

    /**
     * @brief A variable's id from its name or alias.
     *
     * @param[in] _name  the name.
     * @return the id, or D_OPTION_ENV_NONE for a name nothing has.
     */
    D_NODISCARD
    uint32_t find(
        const std::string& _name
    ) const
    {
        return m_find_n(_name.data(),
                        _name.size());
    }

    /**
     * @brief A scope's id from its name.
     *
     * @param[in] _name  the name.
     * @return the id, or D_OPTION_ENV_NONE for a name no scope has.
     */
    D_NODISCARD
    uint32_t find_scope(
        const char* _name
    ) const
    {
        // no name, no scope
        if (_name == D_NULLPTR)
        {
            return D_OPTION_ENV_NONE;
        }

        const struct dj_option_result found =
            d_option_env_find_scope(m_env,
                                    _name,
                                    std::strlen(_name));

        return found.is_ok ? found.payload.value : D_OPTION_ENV_NONE;
    }

    /**
     * @brief Did you mean: the visible name nearest one nothing has.
     *
     * @param[in] _name  the name, as written.
     * @return the name to suggest, or null when nothing is near.
     */
    D_NODISCARD
    const char* suggest(
        const char* _name
    ) const
    {
        return (_name != D_NULLPTR)
                   ? d_option_env_suggest(m_env,
                                          _name,
                                          std::strlen(_name))
                   : D_NULLPTR;
    }

    // 1.2.4
    // Reading
    //   The value in force, through the chain; a variable that is not one
    // reads as false, 0, 0.0 or null.

    /**
     * @brief The value in force as a bool: a BOOL's.
     *
     * @param[in] _var    the variable's id.
     * @param[in] _scope  the scope; D_OPTION_ENV_GLOBAL by default.
     * @return the value; false for a variable that does not exist.
     */
    D_NODISCARD
    bool boolean(
        uint32_t _var,
        uint32_t _scope = D_OPTION_ENV_GLOBAL
    ) const
    {
        return d_option_env_bool(m_env,
                                 _scope,
                                 _var);
    }

    /**
     * @brief The value in force as an integer: an INT's, a CHOICE's or FLAGS's.
     *
     * @param[in] _var    the variable's id.
     * @param[in] _scope  the scope; D_OPTION_ENV_GLOBAL by default.
     * @return the value; 0 for a variable that does not exist.
     */
    D_NODISCARD
    int64_t integer(
        uint32_t _var,
        uint32_t _scope = D_OPTION_ENV_GLOBAL
    ) const
    {
        return d_option_env_int(m_env,
                                _scope,
                                _var);
    }

    /**
     * @brief The value in force as a real: a REAL's.
     *
     * @param[in] _var    the variable's id.
     * @param[in] _scope  the scope; D_OPTION_ENV_GLOBAL by default.
     * @return the value; 0 for a variable that does not exist.
     */
    D_NODISCARD
    double real(
        uint32_t _var,
        uint32_t _scope = D_OPTION_ENV_GLOBAL
    ) const
    {
        return d_option_env_real(m_env,
                                 _scope,
                                 _var);
    }

    /**
     * @brief The value in force as text: a TEXT's, a CHOICE's name, or an INT's
     *        name where its value has one.
     *
     * @param[in] _var    the variable's id.
     * @param[in] _scope  the scope; D_OPTION_ENV_GLOBAL by default.
     * @return the text, borrowed until a binding changes; null for a variable
     *         that does not exist or a value with no text.
     */
    D_NODISCARD
    const char* text(
        uint32_t _var,
        uint32_t _scope = D_OPTION_ENV_GLOBAL
    ) const
    {
        return d_option_env_text(m_env,
                                 _scope,
                                 _var);
    }

    /**
     * @brief The value in force and where it came from.
     *
     * @param[in] _var    the variable.
     * @param[in] _scope  the scope.
     * @return the value; kind 0 for a variable that is not one.
     */
    D_NODISCARD
    struct dj_option_env_value value(
        uint32_t _var,
        uint32_t _scope = D_OPTION_ENV_GLOBAL
    ) const
    {
        struct dj_option_env_value out;

        std::memset(&out,
                    0,
                    sizeof(out));
        (void)d_option_env_get(m_env,
                               _scope,
                               _var,
                               &out);

        return out;
    }

    /**
     * @brief The value in force as text a binding reads back: "true", "-12",
     *        a choice's name, flags' names joined by '|'.
     *
     * @param[in] _var    the variable.
     * @param[in] _scope  the scope.
     * @return the text; empty for a variable that is not one.
     */
    D_NODISCARD
    std::string format(
        uint32_t _var,
        uint32_t _scope = D_OPTION_ENV_GLOBAL
    ) const
    {
        return m_written(_var,
                         _scope,
                         false);
    }

    /**
     * @brief The value in force as text that loads back as it is: as
     *        format, but a TEXT value quoted where it must be
     *        (d_option_env_format_quoted).
     *
     * @param[in] _var    the variable.
     * @param[in] _scope  the scope.
     * @return the text; empty for a variable that is not one.
     */
    D_NODISCARD
    std::string format_quoted(
        uint32_t _var,
        uint32_t _scope = D_OPTION_ENV_GLOBAL
    ) const
    {
        return m_written(_var,
                         _scope,
                         true);
    }

    /**
     * @brief Where the value in force came from.
     *
     * @param[in] _var    the variable's id.
     * @param[in] _scope  the scope; D_OPTION_ENV_GLOBAL by default.
     * @return the source, enum dj_option_env_source; DEFAULT for one unbound;
     *         -1 for a variable that does not exist.
     */
    D_NODISCARD
    int32_t source(
        uint32_t _var,
        uint32_t _scope = D_OPTION_ENV_GLOBAL
    ) const
    {
        return d_option_env_source(m_env,
                                   _scope,
                                   _var);
    }

    // 1.2.5
    // Binding
    //   Each binds in this frame, from the program unless a source is given,
    // and returns whether it succeeded; status() then says why not.

    /**
     * @brief Binds a variable, by name, from text.
     *
     * @param[in] _name    the name, with an optional "scope." before it.
     * @param[in] _value   the text, read as the variable's kind reads it.
     * @param[in] _source  the source.
     * @return true when it was bound.
     */
    bool set(
        const char* _name,
        const char* _value,
        int32_t     _source = D_OPTION_ENV_SOURCE_PROGRAM
    )
    {
        // a name and a value are both needed
        if ( (_name == D_NULLPTR) ||
             (_value == D_NULLPTR) )
        {
            return keep(d_option_fail(
                static_cast<int32_t>(D_OPTION_STATUS_INVALID_ARGUMENT)));
        }

        return keep(d_option_env_assign_from(m_env,
                                             _name,
                                             std::strlen(_name),
                                             _value,
                                             std::strlen(_value),
                                             _source));
    }

    /**
     * @brief Carries out one statement: "name=value", "name", "-name".
     *
     * @param[in] _statement  the statement.
     * @param[in] _source     the source.
     * @return true when it was carried out.
     */
    bool put(
        const char* _statement,
        int32_t     _source = D_OPTION_ENV_SOURCE_PROGRAM
    )
    {
        return keep(d_option_env_put_from(m_env,
                                          _statement,
                                          _source));
    }

    /**
     * @brief Carries out a script of statements.
     *
     * @param[in]  _script        the statements.
     * @param[in]  _source        the source: FILE for a file's text.
     * @param[out] _error_offset  where a failing statement starts; may be
     *                            null.
     * @return true when every statement was carried out.
     */
    bool load(
        const char*  _script,
        int32_t      _source       = D_OPTION_ENV_SOURCE_PROGRAM,
        std::size_t* _error_offset = D_NULLPTR
    )
    {
        return keep(d_option_env_load_from(m_env,
                                           _script,
                                           _source,
                                           _error_offset));
    }

    /**
     * @brief Binds variables from the process's environment, under a prefix.
     *
     * @param[in] _prefix  the prefix; null or empty for none.
     * @return true when every one found was bound.
     */
    bool import_environment(
        const char* _prefix
    )
    {
        return keep(d_option_env_import(m_env,
                                        _prefix));
    }

    /**
     * @brief Binds variables from the process's environment, under a prefix,
     *        telling a report of each one that could not be bound
     *        (d_option_env_import_each).
     *
     * @param[in] _prefix   the prefix; null or empty for none.
     * @param[in] _report   told of each failure; may be null.
     * @param[in] _context  passed to it.
     * @return true when every one found was bound.
     */
    bool import_environment(
        const char*          _prefix,
        fn_option_env_report _report,
        void*                _context
    )
    {
        return keep(d_option_env_import_each(m_env,
                                             _prefix,
                                             _report,
                                             _context));
    }

    /**
     * @brief Checks a value as binding it from a source would, binding
     *        nothing, and gives it as a settings file needs it
     *        (d_option_env_check_from).
     *
     * @param[in]  _name    the name, with a scope if any.
     * @param[in]  _value   the text.
     * @param[in]  _source   the source it would be bound from.
     * @param[out] _text     the value as text; empty when refused.
     * @param[out] _checked  where it resolved, and why refused; may be
     *                       null; its size set by the caller.
     * @return true when binding it would be admitted; status() says why not.
     */
    bool check(
        const char*                   _name,
        const char*                   _value,
        int32_t                       _source,
        std::string&                  _text,
        struct dj_option_env_checked* _checked = D_NULLPTR
    )
    {
        char                    local[64];
        struct dj_option_result result;
        std::size_t             length;

        _text.clear();

        // a name and a value are both needed
        if ( (_name == D_NULLPTR) ||
             (_value == D_NULLPTR) )
        {
            return keep(d_option_fail(
                static_cast<int32_t>(D_OPTION_STATUS_INVALID_ARGUMENT)));
        }

        length = d_option_env_check_from(m_env,
                                         _name,
                                         std::strlen(_name),
                                         _value,
                                         std::strlen(_value),
                                         _source,
                                         local,
                                         sizeof(local),
                                         &result,
                                         _checked);

        // a text that fit the small buffer is copied from it
        if ( (length != static_cast<std::size_t>(-1)) &&
             (length < sizeof(local)) )
        {
            _text.assign(local,
                         length);
        }
        // else the text is formatted again at its full length
        else if (length != static_cast<std::size_t>(-1))
        {
            _text.assign(length + 1u,
                         '\0');
            (void)d_option_env_check_from(m_env,
                                          _name,
                                          std::strlen(_name),
                                          _value,
                                          std::strlen(_value),
                                          _source,
                                          &_text[0],
                                          _text.size(),
                                          &result,
                                          D_NULLPTR);
            _text.resize(length);
        }

        return keep(result);
    }

    /**
     * @brief Removes this frame's bindings of a variable in a scope.
     *
     * @param[in] _var     the variable.
     * @param[in] _scope   the scope.
     * @return true when the variable is one the frame sees.
     */
    bool unset(
        uint32_t _var,
        uint32_t _scope = D_OPTION_ENV_GLOBAL
    )
    {
        return keep(d_option_env_unset(m_env,
                                       _scope,
                                       _var));
    }

    // 1.2.6
    // State
    //   What the last binding did, and the chain's generation.

    /**
     * @brief The last binding's option status.
     *
     * @return the status, an option status code.
     */
    D_NODISCARD
    int32_t status() const
    {
        return m_status;
    }

    /**
     * @brief The generation in force, which moves with every change of the
     *        chain.
     *
     * @return the generation.
     */
    D_NODISCARD
    uint32_t generation() const
    {
        return d_option_env_generation(m_env);
    }

protected:
    /**
     * @brief Keeps a result's status.
     *
     * @param[in] _result  the result.
     * @return whether it succeeded.
     */
    bool keep(
        struct dj_option_result _result
    )
    {
        m_status = d_option_result_status(&_result);

        return _result.is_ok;
    }

    struct dj_option_env* m_env;
    int32_t               m_status;

private:
    /**
     * @brief A value as text, by d_option_env_format or, when quoted,
     *        d_option_env_format_quoted: on the stack, or once more into the
     *        string itself when it is too long for it.
     *
     * @param[in] _var     the variable.
     * @param[in] _scope   the scope.
     * @param[in] _quoted  whether a TEXT value is quoted where it must be.
     * @return the text; empty for a variable that is not one.
     */
    std::string m_written(
        uint32_t _var,
        uint32_t _scope,
        bool     _quoted
    ) const
    {
        char              local[64];
        const std::size_t length = m_write(_var,
                                           _scope,
                                           _quoted,
                                           local,
                                           sizeof(local));

        // a value that would not format gives an empty string
        if (length == static_cast<std::size_t>(-1))
        {
            return std::string();
        }

        // a text that fit the small buffer is taken from it
        if (length < sizeof(local))
        {
            return std::string(local,
                               length);
        }

        std::string whole(length + 1u,
                          '\0');

        (void)m_write(_var,
                      _scope,
                      _quoted,
                      &whole[0],
                      whole.size());
        whole.resize(length);

        return whole;
    }

    /**
     * @brief Writes a value as text into a buffer, as snprintf does.
     *
     * @param[in]  _var       the variable.
     * @param[in]  _scope     the scope.
     * @param[in]  _quoted    whether a TEXT value is quoted where it must be.
     * @param[out] _buffer    where.
     * @param[in]  _capacity  its size.
     * @return the whole text's length, or (std::size_t)-1.
     */
    std::size_t m_write(
        uint32_t    _var,
        uint32_t    _scope,
        bool        _quoted,
        char*       _buffer,
        std::size_t _capacity
    ) const
    {
        return _quoted
                   ? d_option_env_format_quoted(m_env,
                                                _scope,
                                                _var,
                                                _buffer,
                                                _capacity)
                   : d_option_env_format(m_env,
                                         _scope,
                                         _var,
                                         _buffer,
                                         _capacity);
    }

    /**
     * @brief A variable's id from a counted name.
     *
     * @param[in] _name  the name.
     * @param[in] _size  its length.
     * @return the id, or D_OPTION_ENV_NONE.
     */
    uint32_t m_find_n(
        const char* _name,
        std::size_t _size
    ) const
    {
        const struct dj_option_result found = d_option_env_find(m_env,
                                                                _name,
                                                                _size);

        return found.is_ok ? found.payload.value : D_OPTION_ENV_NONE;
    }
};


//==============================================================================
// 2.  A FRAME, OWNED
//==============================================================================

// 2.1    DOptionEnv
//------------------------------------------------------------------------------
// 2.2    A frame, owned
//------------------------------------------------------------------------------
// 2.2.1
// DOptionEnv
//   class: a frame and its storage - room for Bindings bindings,
// Vars declarations and Text bytes of arena, as D_OPTION_ENV_DECLARE sizes
// them - made at construction, a root or a child of another frame, and let
// go of as a child when it goes. Not copied: the frame points into the
// storage. status() says whether construction succeeded.
template<std::size_t Bindings,
         std::size_t Vars = 0u,
         std::size_t Text = 0u>
class DOptionEnv : public DOptionEnvView
{
public:
    /**
     * @brief A root frame, empty.
     */
    DOptionEnv()
        : DOptionEnvView(&m_frame)
    {
        m_init(D_NULLPTR);
    }

    /**
     * @brief A frame in a parent: it sees the parent's declarations and
     *        bindings through its own.
     *
     * @param[in,out] _parent  the parent; it must outlive the frame.
     */
    explicit
    DOptionEnv(
        struct dj_option_env& _parent
    )
        : DOptionEnvView(&m_frame)
    {
        m_init(&_parent);
    }

    /**
     * @brief Lets go of the parent, which then counts this frame a child no
     *        more.
     */
    ~DOptionEnv()
    {
        d_option_env_detach(&m_frame);
    }

    /**
     * @brief Declares one variable.
     *
     * @param[in] _var  the declaration; borrowed, so it must outlive the
     *                  frame.
     * @return its id, or D_OPTION_ENV_NONE with status() saying why.
     */
    uint32_t declare(
        const struct dj_option_env_var& _var
    )
    {
        const struct dj_option_result declared = d_option_env_declare(&m_frame,
                                                                      &_var);

        return keep(declared) ? declared.payload.value : D_OPTION_ENV_NONE;
    }

    /**
     * @brief Declares a schema, its ids consecutive.
     *
     * @param[in] _schema  the table; borrowed.
     * @param[in] _count   its rows.
     * @return the first id, or D_OPTION_ENV_NONE with status() saying why.
     */
    uint32_t declare_all(
        const struct dj_option_env_var* _schema,
        uint32_t                        _count
    )
    {
        const struct dj_option_result declared =
            d_option_env_declare_all(&m_frame,
                                     _schema,
                                     _count);

        return keep(declared) ? declared.payload.value : D_OPTION_ENV_NONE;
    }

    /**
     * @brief Names the frame's scopes: scope s, from 1, is _names[s - 1].
     *
     * @param[in] _names  the names; borrowed.
     * @param[in] _count  how many.
     * @return true when they were named.
     */
    bool set_scopes(
        const char* const* _names,
        uint32_t           _count
    )
    {
        return keep(d_option_env_set_scopes(&m_frame,
                                            _names,
                                            _count));
    }

    /**
     * @brief Names the frame, as a djin is named.
     *
     * @param[in] _name  an identifier; borrowed.
     * @return true when it was named.
     */
    bool set_name(
        const char* _name
    )
    {
        return keep(d_option_env_set_name(&m_frame,
                                          _name));
    }

    /**
     * @brief Removes every binding of this frame.
     */
    void clear()
    {
        d_option_env_clear(&m_frame);

        return;
    }

private:
    // non-copyable: the frame points into the storage
    D_DELETED_FN(DOptionEnv(const DOptionEnv& _other))

    D_DELETED_FN(DOptionEnv& operator=(const DOptionEnv& _other))

    /**
     * @brief Makes the frame over the storage, under a parent if one is
     *        given.
     *
     * @param[in,out] _parent  the parent, or null.
     */
    void m_init(
        struct dj_option_env* _parent
    )
    {
        // a view that started well takes its parent
        if ( (keep(D_OPTION_ENV_VIEW(&m_frame,
                                     m_storage))) &&
             (_parent != D_NULLPTR) )
        {
            (void)keep(d_option_env_set_parent(&m_frame,
                                               _parent));
        }

        return;
    }

    D_OPTION_ENV_DECLARE(storage_type,
                         Bindings,
                         Vars,
                         Text);

    struct dj_option_env m_frame;
    storage_type         m_storage;
};


//==============================================================================
// 3.  A SCOPED OVERRIDE
//==============================================================================

// 3.1    DOptionEnvOverride
//------------------------------------------------------------------------------
// 3.2    A scoped override
//------------------------------------------------------------------------------
// 3.2.1
// DOptionEnvOverride
//   class: a variable forced from the OVERRIDE source, by name and from text,
// for the object's life - nothing a file, the environment or the command
// line says outranks it - and given back when it ends: the OVERRIDE binding
// the frame had in that scope before, or none. That binding comes back as it
// was: a text the program lent is lent again, and one the frame had copied is
// copied again. Where the frame's text has no room for the copy any more, the
// variable is left with no OVERRIDE binding, never with this one's. Overrides
// of one variable end in the reverse order they began, as scopes do. ok() says
// whether the override holds; one that failed changes nothing.
class DOptionEnvOverride
{
public:
    /**
     * @brief Forces a variable.
     *
     * @param[in,out] _env    the frame to bind in; it must outlive the
     *                        override.
     * @param[in]     _name   the name, with an optional "scope." before it.
     * @param[in]     _value  the text, read as the variable's kind reads it.
     */
    DOptionEnvOverride(
        struct dj_option_env& _env,
        const char*           _name,
        const char*           _value
    )
        : m_env(&_env),
          m_name((_name != D_NULLPTR) ? _name : ""),
          m_before(),
          m_value(),
          m_var(D_OPTION_ENV_NONE),
          m_scope(D_OPTION_ENV_GLOBAL),
          m_status(static_cast<int32_t>(D_OPTION_STATUS_INVALID_ARGUMENT)),
          m_had(false),
          m_copied(false)
    {
        // a name and a value are both needed
        if ( (_name == D_NULLPTR) ||
             (_value == D_NULLPTR) )
        {
            return;
        }

        struct dj_option_result result = d_option_env_resolve(m_env,
                                                              m_name.data(),
                                                              m_name.size(),
                                                              &m_scope);

        // a name the frame does not know leaves nothing to restore
        if (!result.is_ok)
        {
            m_status = d_option_result_status(&result);

            return;
        }

        const uint32_t var = result.payload.value;

        // the frame's own OVERRIDE binding in the scope is the one in force
        // there whenever it has one: nothing outranks it
        struct dj_option_env_layer first;
        const std::size_t          layers = d_option_env_layers(m_env,
                                                                m_scope,
                                                                var,
                                                                &first,
                                                                1u);

        m_had = ( (layers != static_cast<std::size_t>(-1))  &&
                  (layers >= 1u)                            &&
                  (first.frame == m_env)                    &&
                  (first.scope == m_scope)                  &&
                  (first.value.source ==
                   static_cast<int32_t>(D_OPTION_ENV_SOURCE_OVERRIDE)) );

        // what the frame had is kept for the restore: its value, and a text
        // that is the frame's own copy, which the override may take the room
        // of
        if (m_had)
        {
            m_value  = first.value;
            m_copied = m_in_frame(first.value);
        }

        if (m_copied)
        {
            m_before = first.value.text;
        }

        result   = d_option_env_assign_from(m_env,
                                            m_name.data(),
                                            m_name.size(),
                                            _value,
                                            std::strlen(_value),
                                            D_OPTION_ENV_SOURCE_OVERRIDE);
        m_status = d_option_result_status(&result);
        m_var    = result.is_ok ? var : D_OPTION_ENV_NONE;
    }

    /**
     * @brief Gives the variable back.
     */
    ~DOptionEnvOverride()
    {
        // nothing was overridden, or what was is back
        if ( (m_var == D_OPTION_ENV_NONE) ||
             ( (m_had) &&
               (m_restore()) ) )
        {
            return;
        }

        (void)d_option_env_unset_from(m_env,
                                      m_scope,
                                      m_var,
                                      D_OPTION_ENV_SOURCE_OVERRIDE);
    }

    /**
     * @brief Whether the override holds.
     *
     * @return true when it does.
     */
    D_NODISCARD
    bool ok() const
    {
        return (m_var != D_OPTION_ENV_NONE);
    }

    /**
     * @brief The option status of making the override.
     *
     * @return the status, an option status code.
     */
    D_NODISCARD
    int32_t status() const
    {
        return m_status;
    }

private:
    // non-copyable: the restoring is one object's
    D_DELETED_FN(DOptionEnvOverride(const DOptionEnvOverride& _other))

    D_DELETED_FN(DOptionEnvOverride& operator=(
                     const DOptionEnvOverride& _other))

    /**
     * @brief Whether a value is a text the frame holds a copy of, rather than
     *        one it was lent.
     *
     * @param[in] _value  the value, one of the frame's bindings.
     * @return true when it is.
     */
    bool m_in_frame(
        const struct dj_option_env_value& _value
    ) const
    {
        const std::less<const char*> before;

        return ( (_value.kind ==
                  static_cast<int32_t>(D_OPTION_ENV_KIND_TEXT))  &&
                 (_value.text != D_NULLPTR)                      &&
                 (m_env->text != D_NULLPTR)                      &&
                 (!before(_value.text,
                          m_env->text))                          &&
                 (before(_value.text,
                         m_env->text + m_env->text_capacity)) );
    }

    /**
     * @brief Binds what the frame had before the override again.
     *
     * @return true when it was bound; false when its text has no room.
     */
    bool m_restore()
    {
        const struct dj_option_result result = m_copied
            ? d_option_env_assign_from(m_env,
                                       m_name.data(),
                                       m_name.size(),
                                       m_before.data(),
                                       m_before.size(),
                                       D_OPTION_ENV_SOURCE_OVERRIDE)
            : d_option_env_set_value(m_env,
                                     m_scope,
                                     m_var,
                                     D_OPTION_ENV_SOURCE_OVERRIDE,
                                     &m_value);

        return result.is_ok;
    }

    struct dj_option_env*      m_env;
    std::string                m_name;
    std::string                m_before;  // the text, when m_copied
    struct dj_option_env_value m_value;   // the binding's value, when m_had
    uint32_t                   m_var;     // D_OPTION_ENV_NONE: nothing to give
                                          // back
    uint32_t                   m_scope;
    int32_t                    m_status;
    bool                       m_had;     // the frame had its own before
    bool                       m_copied;  // and it was a text of the frame's
};

NS_END  // djinterp

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_OPTION_ENV_HPP
