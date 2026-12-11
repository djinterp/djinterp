/*******************************************************************************
* djinterp [c][tools]                                                  dbanner.c
*
* Banner extension:
*   The reference extension.  It supplies node types, attributes and source
* geometry, and nothing else in the tool knows what a banner is.  Everything a
* stylesheet can say about a banner is a consequence of those three.
*   A banner is read in either of two comment forms, the same template in
* each: C's, a slash and a run of stars to a run of stars and a slash, with
* `* ` before every line between, and the `#` form a CMake file carries, `#`
* and a run of stars at either end, with `# ` before every line between.
* The columns are the same in both, so one sheet judges both.
*
*
* path:      /src/djinterp/tools/dawk/dbanner.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.20
*                                                            revised: 2026.10.16
*******************************************************************************/
#include "../../../../inc/djinterp/tools/dawk/dbanner.h"  // corresponding header
// std
#include <stdio.h>   // FILE, fopen, fgets, snprintf
#include <string.h>  // strlen, strchr, strrchr, strncmp, strstr, memcpy
// djinterp
#include "../../../../inc/djinterp/tools/dawk/dedit.h"  // d_edit_trim_end


/**
 * @brief Adds one `* label: value` banner field as a node with its label
 *        recorded as an attribute and the value's columns measured.
 *
 * @param[in,out] _tree         the node tree.
 * @param[in]     _banner       the banner node's index.
 * @param[in]     _name         the name.
 * @param[in]     _line         the line's text.
 * @param[in]     _length       the length of `_line`, in bytes.
 * @param[in]     _value_start  the column the value starts at, counted from 0.
 * @param[in]     _line_number  the line's number.
 * @return the field node's index; D_DSS_NO_INDEX when it cannot be stored.
 *
 * The value's start column is what the guide's "values all begin on character
 * 14" rule compares against.
 */
static
uint32_t
d_internal_field(
    struct dj_node_tree* _tree,
    uint32_t             _banner,
    const char*          _name,
    const char*          _line,
    size_t               _length,
    size_t               _value_start,
    uint32_t             _line_number
)
{
    const uint32_t field = d_node_add(_tree,
                                      _banner,
                                      "field");

    // no field node made
    if (field == D_DSS_NO_INDEX)
    {
        return D_DSS_NO_INDEX;
    }

    (void)d_node_set_attribute(_tree,
                               field,
                               "name",
                               _name);

    struct dj_node* const field_node = d_node_at(_tree,
                                                 field);

    field_node->start_column = 1u;
    field_node->width        = (uint32_t)_length;
    field_node->end_column = (uint32_t)_length;
    field_node->line       = _line_number;

    const uint32_t value = d_node_add(_tree,
                                      field,
                                      "value");

    // a field with no value
    if (value == D_DSS_NO_INDEX)
    {
        return field;
    }

    size_t end = _length;

    // the value's blanks at the end aside
    while ( (end > _value_start)     &&
            (_line[end - 1u] == ' ') )
    {
        --end;
    }

    struct dj_node* const value_node = d_node_at(_tree,
                                                 value);

    value_node->start_column = (uint32_t)(_value_start + 1u);
    value_node->end_column   = (uint32_t)end;
    value_node->width        = (uint32_t)(end - _value_start);
    value_node->line         = _line_number;

    (void)d_node_set_text(_tree,
                          value,
                          _line + _value_start,
                          end - _value_start);

    return field;
}

/**
 * @brief Finds a field label - `created:`, `date:`, `revised:` - only where it
 *        begins a word.
 *
 * @param[in] _line   the line's text.
 * @param[in] _label  the label.
 * @return where the label begins; NULL when it does not begin a word anywhere
 *         on the line.
 *
 * A plain substring search finds `date:` inside `update:`, and the label repair
 * then rewrites prose: `read-copy-update:` became `read-copy-upcreated:` in a
 * run over this tree.  A label is a whole word or it is not a label.
 */
static
const char*
d_internal_find_label(
    const char* _line,
    const char* _label
)
{
    const char* scan = _line;

    // each place the label appears
    while ((scan = strstr(scan,
                          _label)) != NULL)
    {
        // the label as a word of its own, not inside another
        if ( (scan == _line)    ||
             (scan[-1] == ' ')  ||
             (scan[-1] == '\t') )
        {
            return scan;
        }

        ++scan;
    }

    return NULL;
}

/**
 * @brief Attaches the literal label a field was written with - `created`,
 *        `date`, `link(s)` - as a child node, measured where it sits on the
 *        line.
 *
 * @param[in,out] _tree         the node tree.
 * @param[in]     _field        the field.
 * @param[in]     _spelling     the label as written.
 * @param[in]     _column       the column, counted from 1.
 * @param[in]     _line_number  the line's number.
 *
 * The field's `name` attribute is the canonical meaning; this node is the
 * spelling.  Keeping them apart is what lets a sheet say "this means created
 * but is spelled date".
 */
static
void
d_internal_label(
    struct dj_node_tree* _tree,
    uint32_t             _field,
    const char*          _spelling,
    size_t               _column,
    uint32_t             _line_number
)
{
    // no field, no label
    if (_field == D_DSS_NO_INDEX)
    {
        return;
    }

    const uint32_t label = d_node_add(_tree,
                                      _field,
                                      "label");

    if (label == D_DSS_NO_INDEX)
    {
        return;
    }

    struct dj_node* const node = d_node_at(_tree,
                                           label);

    node->start_column = (uint32_t)_column;
    node->width        = (uint32_t)strlen(_spelling);
    node->end_column   = (uint32_t)(_column + strlen(_spelling) - 1u);
    node->line         = _line_number;

    (void)d_node_set_text(_tree,
                          label,
                          _spelling,
                          strlen(_spelling));

    return;
}

/**
 * @brief Makes a date field's own geometry cover its label and its value, so a
 *        rule can anchor `created: 2026.07.14` as the unit the guide describes.
 *
 * @param[in] _tree          the node tree.
 * @param[in] _field         the field.
 * @param[in] _label_column  the column the label starts at.
 *
 * Anchoring only the value moves it within the field; when the label has
 * drifted right, that cannot bring the pair back to column 80, and the line is
 * reported as unfixable when it is not.
 */
static
void
d_internal_span_unit(
    struct dj_node_tree* _tree,
    uint32_t             _field,
    size_t               _label_column
)
{
    struct dj_node* field = d_node_at(_tree,
                                      _field);

    if ( (!field)                               ||
         (field->first_child == D_DSS_NO_INDEX) )
    {
        return;
    }

    const uint32_t value_end = d_node_at(_tree,
                                         field->first_child)
                                   ->end_column;

    // re-fetched: a node pointer is only good until the next insertion
    field = d_node_at(_tree,
                      _field);

    field->start_column = (uint32_t)_label_column;
    field->end_column   = value_end;
    field->width        = value_end - (uint32_t)_label_column + 1u;

    return;
}

/**
 * @brief Where, in a root, the part a banner spells begins.
 *
 * @param[in] _root    the tree's root.
 * @param[in] _length  the length of `_root`, in bytes.
 * @return the offset where the part begins; 0 when the root names no such
 *         directory.
 *
 * A banner's path starts at the repository: /inc/djinterp/...,
 * /src/djinterp/..., /tests/..., /build/cmake/...  So the part begins at the
 * root's last `inc`, `src`, `tests` or `build` directory, however far below it
 * the root reaches and whatever stands above it - a checkout's own directory, a
 * copy made elsewhere.  A root that names none of them is taken by its last two
 * directories, which is what every root was taken by before, and was right only
 * for a root exactly two deep.
 */
static
size_t
d_internal_repository_part(
    const char* _root,
    size_t      _length
)
{
    static const char* const tops[] = { "inc", "src", "tests", "build" };
    const size_t             count  = sizeof(tops) / sizeof(tops[0]);
    size_t                   end    = _length;
    size_t                   base   = _length;
    unsigned                 seen   = 0u;

    // each directory of the root, the last first
    while (end > 0u)
    {
        size_t start = end;

        // back to the directory's start
        while ( (start > 0u)               &&
                (_root[start - 1u] != '/') )
        {
            --start;
        }

        // inc, src, tests and build mark where the repository's part starts
        for (size_t which = 0u; which < count; ++which)
        {
            if ( ((end - start) == strlen(tops[which])) &&
                 (memcmp(_root + start,
                         tops[which],
                         end - start) == 0) )
            {
                return start;
            }
        }

        end = (start > 0u) ? (start - 1u) : 0u;
    }

    // none of them: the last two directories
    while (base > 0u)
    {
        // the second slash from the end
        if ( (_root[base - 1u] == '/') &&
             (++seen == 2u) )
        {
            break;
        }

        --base;
    }

    return base;
}

/*
d_banner_file
  The file node and the three facts every sheet may read off it.  Factored out
of d_banner_build so a file with no banner still gets the same node, and the
driver can go on to check everything else about it.
  Long as the root, the subsystem, the guard and the stated path are each
derived from the file's path here, one step after another.
*/
uint32_t
d_banner_file(
    struct dj_node_tree* _tree,
    const char*          _path,
    const char*          _root
)
{
    const uint32_t file = d_node_add(_tree,
                                     D_DSS_NO_INDEX,
                                     "file");

    // no file node made
    if (file == D_DSS_NO_INDEX)
    {
        return D_DSS_NO_INDEX;
    }

    size_t root_length = strlen(_root);

    // the root's trailing slashes aside
    while ( (root_length > 0)                &&
            (_root[root_length - 1u] == '/') )
    {
        --root_length;
    }

    const char* relative = _path;

    // a path under the root is read from there
    if ((strncmp(_path,
                 _root,
                 root_length) == 0) &&
        (_path[root_length] == '/'))
    {
        relative = _path + root_length + 1u;
    }

    // the root as a sheet reads it is two directories, inc/djinterp or
    // src/djinterp, and a file's path is its way down from there: the
    // subsystem a banner names, the guard a header carries and the path a
    // banner states are each derived from the two.  A run may name a root
    // further down - one subsystem, one directory - and what the root
    // reaches below those two directories is then part of the file's path,
    // so that a sheet says the same of a file whichever root it was read
    // under.
    const size_t base  = d_internal_repository_part(_root,
                                                    root_length);
    size_t       split = base;
    unsigned     seen  = 0u;

    // two directories below where the repository's part starts
    while (split < root_length)
    {
        if ( (_root[split] == '/') &&
             (++seen == 2u) )
        {
            break;
        }

        ++split;
    }

    char         repository[256]          = {0};
    char         below[D_BANNER_LINE_MAX] = "";
    const size_t lower                    = (split < root_length) ? (root_length - split - 1u)
                                               : 0u;

    // what the root reaches below those two joins the path
    if ( (lower > 0u)                                      &&
         ((lower + strlen(relative) + 2u) < sizeof(below)) )
    {
        memcpy(below,
               _root + split + 1u,
               lower);
        below[lower] = '/';
        memcpy(below + lower + 1u,
               relative,
               strlen(relative) + 1u);
        relative = below;
    }

    (void)d_node_set_attribute(_tree,
                               file,
                               "path",
                               relative);

    if ( (split > base)                        &&
         ((split - base) < sizeof(repository)) )
    {
        memcpy(repository,
               _root + base,
               split - base);
        repository[split - base] = '\0';

        (void)d_node_set_attribute(_tree,
                                   file,
                                   "root",
                                   repository);
    }

    const char* const slash = strrchr(relative,
                                      '/');

    (void)d_node_set_attribute(_tree,
                               file,
                               "name",
                               slash ? (slash + 1) : relative);

    char top[256] = {0};

    const char* const first = strchr(relative,
                                     '/');

    if ( (first)                                    &&
         ((size_t)(first - relative) < sizeof(top)) )
    {
        memcpy(top,
               relative,
               (size_t)(first - relative));
        top[first - relative] = '\0';
    }
    else
    {
        top[0] = '\0';
    }

    // under build/, the subsystem a file builds or tests is the directory
    // after the last `djinterp` on its way down, as it is under inc/ and
    // src/: build/cmake/config/testing/djinterp/tools/dawk is tools.  A file
    // with no such directory keeps its first.
    if ( (split > base)                &&
         ((split - base) >= 5u)        &&
         (strncmp(_root + base,
                  "build",
                  5u) == 0)            &&
         ( ((split - base) == 5u)    ||
           (_root[base + 5u] == '/') ) )
    {
        const char* found = NULL;

        for (const char* at = strstr(relative,
                                     "djinterp/"); at;
             at = strstr(at + 1,
                         "djinterp/"))
        {
            // a whole directory, not the end of a longer name
            if ( (at == relative) ||
                 (at[-1] == '/') )
            {
                found = at + strlen("djinterp/");
            }
        }

        const char* const end = found ? strchr(found,
                                               '/') : NULL;

        if ( (end) &&
             ((size_t)(end - found) < sizeof(top)) )
        {
            memcpy(top,
                   found,
                   (size_t)(end - found));
            top[end - found] = '\0';
        }
    }

    (void)d_node_set_attribute(_tree,
                               file,
                               "top",
                               top);

    return file;
}

/*
d_banner_build
  Reads a header's banner block and builds the node tree for it.  Returns the
banner node, or D_DSS_NO_INDEX when the file has no banner at all - which is
itself a finding, and is counted by the caller rather than reported here.
  Long as a banner's lines are read top to bottom in one pass, each field
becoming its node as it is met, in both its C and its `#` form.
*/
uint32_t
d_banner_build(
    struct dj_node_tree* _tree,
    const char*          _path,
    const char*          _root
)
{
    FILE* const handle = fopen(_path,
                               "rb");

    // a file that will not open has no banner
    if (!handle)
    {
        return D_DSS_NO_INDEX;
    }

    char buffer[D_BANNER_LINE_MAX] = {0};

    // an empty file has none
    if (!fgets(buffer,
               (int)sizeof(buffer),
               handle))
    {
        (void)fclose(handle);

        return D_DSS_NO_INDEX;
    }

    size_t length = d_edit_trim_end(buffer,
                                    strlen(buffer));

    // the `#` form opens with `#*`; its lines begin `# ` where C's begin `* `
    const bool hashed = ( (length >= 2u)     &&
                          (buffer[0] == '#') &&
                          (buffer[1] == '*') );
    const char lead   = hashed ? '#' : '*';

    // a file whose first line is not an opening rule has no banner
    if ( (length < 2u) ||
         ( ( (buffer[0] != '/') ||
             (buffer[1] != '*') ) &&
           (!hashed) ) )
    {
        (void)fclose(handle);

        return D_DSS_NO_INDEX;
    }

    // the banner hangs beneath a file node rather than standing alone, so a
    // derivation such as top-level-dir() reads a fact off an ancestor rather
    // than being handed the path out of band.  It is also the shape the tree
    // has to take once anything below the banner is modelled.
    const uint32_t file = d_banner_file(_tree,
                                        _path,
                                        _root);

    const uint32_t banner = d_node_add(_tree,
                                       file,
                                       "banner");

    const uint32_t open_rule = d_node_add(_tree,
                                          banner,
                                          "rule");

    struct dj_node* rule_node = d_node_at(_tree,
                                          open_rule);

    rule_node->width      = (uint32_t)length;
    rule_node->end_column = (uint32_t)length;
    rule_node->line       = 1;

    (void)d_node_set_attribute(_tree,
                               open_rule,
                               "position",
                               "open");
    (void)d_node_set_text(_tree,
                          open_rule,
                          buffer,
                          length);

    uint32_t line_number = 1;

    // line by line, until the banner closes
    while (fgets(buffer,
                 (int)sizeof(buffer),
                 handle))
    {
        ++line_number;

        length = d_edit_trim_end(buffer,
                                 strlen(buffer));

        // the closing rule is a run of '*' then '/', and nothing else.  A
        // looser test ends the banner on any prose line that happens to end
        // in a slash, of which this tree has 158; the banner is then
        // truncated and every field after the cut reads as missing.  In the
        // `#` form it is `#` then a run of '*', as the opening rule is.
        bool is_close = (hashed)
                      ? ( (length >= 2u)     &&
                          (buffer[0] == '#') )
                      : ( (length >= 2u)               &&
                          (buffer[length - 1u] == '/') );

        // a closing rule is all stars
        for (size_t at = (hashed) ? 1u : 0u;
             ( (is_close)                                   &&
               (at < ( (hashed) ? length : (length - 1u) )) );
             ++at)
        {
            if (buffer[at] != '*')
            {
                is_close = false;
            }
        }

        if (is_close)
        {
            const uint32_t close_rule = d_node_add(_tree,
                                                   banner,
                                                   "rule");

            struct dj_node* const close_node = d_node_at(_tree,
                                                         close_rule);

            close_node->width      = (uint32_t)length;
            close_node->end_column = (uint32_t)length;
            close_node->line       = line_number;

            (void)d_node_set_attribute(_tree,
                                       close_rule,
                                       "position",
                                       "close");
            (void)d_node_set_text(_tree,
                                  close_rule,
                                  buffer,
                                  length);
            break;
        }

        // the title line carries the subsystem tag and the file name
        if (line_number == 2)
        {
            const uint32_t title = d_node_add(_tree,
                                              banner,
                                              "title");

            struct dj_node* const title_node = d_node_at(_tree,
                                                         title);

            title_node->width      = (uint32_t)length;
            title_node->end_column = (uint32_t)length;
            title_node->line       = line_number;

            (void)d_node_set_text(_tree,
                                  title,
                                  buffer,
                                  length);

            // A title may carry a tag list, `[config][db]`: one tag node per
            // bracketed group, contiguous, each measured where it sits.
            for (const char* open_bracket = strchr(buffer,
                                                   '[');
                 open_bracket;
                 )
            {
                const char* const close_bracket = strchr(open_bracket,
                                                         ']');

                if (!close_bracket)
                {
                    break;
                }

                const uint32_t tag = d_node_add(_tree,
                                                title,
                                                "tag");

                struct dj_node* const tag_node = d_node_at(_tree,
                                                           tag);

                tag_node->start_column =
                    (uint32_t)(open_bracket - buffer) + 2u;
                tag_node->width        =
                    (uint32_t)(close_bracket - open_bracket) - 1u;
                tag_node->end_column   =
                    (uint32_t)(close_bracket - buffer);
                tag_node->line         = line_number;

                (void)d_node_set_text(_tree,
                                      tag,
                                      open_bracket + 1,
                                      (size_t)(close_bracket - open_bracket)
                                      - 1u);

                // the list ends at the first character that is not a bracket
                open_bracket = (close_bracket[1] == '[') ? (close_bracket + 1)
                                                         : NULL;
            }

            size_t name_start = length;

            while ( (name_start > 0)                 &&
                    (buffer[name_start - 1u] != ' ') )
            {
                --name_start;
            }

            if (name_start < length)
            {
                const uint32_t name = d_node_add(_tree,
                                                 title,
                                                 "name");

                struct dj_node* const name_node = d_node_at(_tree,
                                                            name);

                name_node->start_column = (uint32_t)(name_start + 1u);
                name_node->end_column   = (uint32_t)length;
                name_node->width        = (uint32_t)(length - name_start);
                name_node->line         = line_number;

                (void)d_node_set_text(_tree,
                                      name,
                                      buffer + name_start,
                                      length - name_start);
            }

            continue;
        }

        static const struct
        {
            const char* prefix;
            const char* name;
        }
        fields[] =
        {
            { "* path:",      "path"   },
            { "* link(s):",   "link"   },
            { "* link:",      "link"   },
            { "* author(s):", "author" }
        };

        bool handled = false;

        // the four fields a banner names by prefix
        for (size_t which = 0; which < 4u; ++which)
        {
            // the table's prefixes are C's; the form's own lead replaces `*`
            char prefix[32] = {0};

            (void)snprintf(prefix,
                           sizeof(prefix),
                           "%c%s",
                           lead,
                           fields[which].prefix + 1);

            const size_t prefix_length = strlen(prefix);

            // not this field
            if (strncmp(buffer,
                        prefix,
                        prefix_length) != 0)
            {
                continue;
            }

            size_t value_start = prefix_length;

            while ( (value_start < length)       &&
                    (buffer[value_start] == ' ') )
            {
                ++value_start;
            }

            const uint32_t field = d_internal_field(_tree,
                                                    banner,
                                                    fields[which].name,
                                                    buffer,
                                                    length,
                                                    value_start,
                                                    line_number);

            // the spelling is the prefix without "* " and without the colon
            char spelling[32] = {0};

            const size_t spelling_length = strlen(fields[which].prefix) - 3u;

            (void)memcpy(spelling,
                         fields[which].prefix + 2,
                         spelling_length);

            spelling[spelling_length] = '\0';

            d_internal_label(_tree,
                             field,
                             spelling,
                             3u,
                             line_number);

            handled = true;
            break;
        }

        // created: and revised: sit inside other lines, not at their start
        // `date:` is an old holdover for `created:`.  It is recognised as a
        // created field - that is what it means - and its label child keeps
        // the spelling it was written with, so the sheet can correct it.  A
        // line carrying both is read as created, and the stray `date:` is
        // left inside the value for the format rule to reject.
        const char* created = d_internal_find_label(buffer,
                                                    "created:");
        const char* spelled = "created";

        if (!created)
        {
            created = d_internal_find_label(buffer,
                                            "date:");
            spelled = "date";
        }

        const char* const revised = d_internal_find_label(buffer,
                                                          "revised:");

        if (created)
        {
            const size_t label_at = (size_t)(created - buffer);
            const size_t at       = label_at + strlen(spelled) + 1u;
            size_t       vs       = at;

            while ( (vs < length)       &&
                    (buffer[vs] == ' ') )
            {
                ++vs;
            }

            const uint32_t field = d_internal_field(_tree,
                                                    banner,
                                                    "created",
                                                    buffer,
                                                    length,
                                                    vs,
                                                    line_number);

            d_internal_label(_tree,
                             field,
                             spelled,
                             label_at + 1u,
                             line_number);
            d_internal_span_unit(_tree,
                                 field,
                                 label_at + 1u);

            handled = true;
        }

        if (revised)
        {
            const size_t label_at = (size_t)(revised - buffer);
            const size_t at       = label_at + strlen("revised:");
            size_t       vs       = at;

            while ( (vs < length)       &&
                    (buffer[vs] == ' ') )
            {
                ++vs;
            }

            const uint32_t field = d_internal_field(_tree,
                                                    banner,
                                                    "revised",
                                                    buffer,
                                                    length,
                                                    vs,
                                                    line_number);

            d_internal_label(_tree,
                             field,
                             "revised",
                             label_at + 1u,
                             line_number);
            d_internal_span_unit(_tree,
                                 field,
                                 label_at + 1u);

            handled = true;
        }

        (void)handled;
    }

    (void)fclose(handle);

    // a field the guide requires but the banner never carried is emitted as
    // an absent node.  A rule cannot match a node that does not exist, so
    // `required` would otherwise assert nothing at all.
    static const char* const mandatory[] =
    {
        "path", "link", "author", "created", "revised"
    };

    // every mandatory field, present or noted absent
    for (size_t which = 0; which < 5u; ++which)
    {
        bool seen = false;

        // a field's name is an attribute value, so it is text, not a symbol
        const uint32_t wanted = d_node_find_text(_tree,
                                                 mandatory[which]);

        for (uint32_t at = 0; at < (uint32_t)d_node_count(_tree); ++at)
        {
            const struct dj_node* const node = d_node_at(_tree,
                                                         at);

            if ( (!node)                  ||
                 (node->parent != banner) )
            {
                continue;
            }

            for (uint32_t which_attribute = 0;
                 which_attribute < node->attribute_count;
                 ++which_attribute)
            {
                const struct dj_node_attribute* const attribute =
                    d_node_attribute_at(_tree,
                                        node->first_attribute
                                        + which_attribute);

                if ( (attribute)                  &&
                     (attribute->value == wanted) )
                {
                    seen = true;
                    break;
                }
            }

            if (seen)
            {
                break;
            }
        }

        // present
        if (seen)
        {
            continue;
        }

        const uint32_t absent = d_node_add(_tree,
                                           banner,
                                           "field");

        // an absent one becomes a node, so a rule can see it
        if (absent != D_DSS_NO_INDEX)
        {
            (void)d_node_set_attribute(_tree,
                                       absent,
                                       "name",
                                       mandatory[which]);

            d_node_at(_tree,
                      absent)->present = false;
        }
    }

    return banner;
}
