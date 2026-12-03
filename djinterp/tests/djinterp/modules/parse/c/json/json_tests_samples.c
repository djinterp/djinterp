/*******************************************************************************
* djinterp [c][parse]                                       json_tests_samples.c
*
* The JSON reader's suite, block "samples": two descriptions the djinterp
* program wrote (`djinterp help --format=json`, and the same from its `set`
* command), read whole into a tree and held to what they say. The files are
* in data/ beside this unit; the test leaf gives them to it as arrays, made
* when it is configured, so no test opens a file.
*
*
* path:      /tests/djinterp/modules/parse/c/json/json_tests_samples.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.01
*                                                            revised: 2026.12.01
*******************************************************************************/
#include "./json_tests.h"  // corresponding header


// the two samples, as the test leaf writes them at its configure step
extern const unsigned char d_tests_json_sample_djinterp_help[];
extern const size_t        d_tests_json_sample_djinterp_help_size;
extern const unsigned char d_tests_json_sample_djinterp_set_help[];
extern const size_t        d_tests_json_sample_djinterp_set_help_size;

// dj_tests_json_sample
//   struct: a sample's reading: a tree on storage that holds it.
struct dj_tests_json_sample
{
    struct dj_tests_json_run  run;
    struct dj_parse_json_tree tree;
    struct dj_parse_json_node nodes[4096];
    char                      text[65536];
    bool                      read;
};

/*
d_tests_json_sample_read
  Reads a sample into the record's tree.
*/
static void
d_tests_json_sample_read(
    struct dj_tests_json_sample* _s,
    const unsigned char*         _bytes,
    size_t                       _size
)
{
    d_tests_json_open(&_s->run, (const char*)_bytes, _size, 0u, false);
    d_parse_json_tree_init(&_s->tree, _s->nodes, 4096u, _s->text,
                           (uint32_t)sizeof(_s->text));
    _s->read = d_parse_json_tree_read(&_s->tree, &_s->run.reader);
}

/*
d_tests_json_text_is
  Whether a node is a string of this text.
*/
static bool
d_tests_json_text_is(
    const struct dj_parse_json_tree* _tree,
    uint32_t                         _index,
    const char*                      _text
)
{
    const char* text = d_parse_json_tree_text(_tree, _index, NULL);

    return ( (text != NULL) && (strcmp(text, _text) == 0) );
}

/*
d_tests_json_count_of
  A container's count, or 0xFFFFFFFF for an index that names none.
*/
static uint32_t
d_tests_json_count_of(
    const struct dj_parse_json_tree* _tree,
    uint32_t                         _index
)
{
    const struct dj_parse_json_node* node =
        d_parse_json_tree_node(_tree, _index);

    return (node != NULL) ? node->count : 0xFFFFFFFFu;
}

/*
d_tests_json_is_null
  Whether a node is there and is null.
*/
static bool
d_tests_json_is_null(
    const struct dj_parse_json_tree* _tree,
    uint32_t                         _index
)
{
    const struct dj_parse_json_node* node =
        d_parse_json_tree_node(_tree, _index);

    return ( (node != NULL) && (node->kind == (uint8_t)D_PARSE_JSON_NULL) );
}

/*
d_tests_json_setting
  The setting of a name among a description's settings, or no node.
*/
static uint32_t
d_tests_json_setting(
    const struct dj_parse_json_tree* _tree,
    uint32_t                         _settings,
    const char*                      _name
)
{
    const struct dj_parse_json_node* list =
        d_parse_json_tree_node(_tree, _settings);
    uint32_t                         i;

    for (i = (list != NULL) ? list->first : D_PARSE_JSON_NO_NODE;
         i != D_PARSE_JSON_NO_NODE;
         i = _tree->nodes[i].next)
    {
        if (d_tests_json_text_is(_tree,
                                 d_parse_json_tree_member(_tree, i, "name",
                                                          4u),
                                 _name))
        {
            return i;
        }
    }

    return D_PARSE_JSON_NO_NODE;
}

/*
d_tests_json_samples_help
  The program's whole description.
  Tests the following:
  - it is JSON, read with nothing reported, its ten members in order
  - its 64 settings, 5 djins and 9 reserved names are each there
  - an exit status is an exact integer; a setting's default is null where
    the description says so, and its range missing where it gives none
*/
bool
d_tests_json_samples_help(void)
{
    static struct dj_tests_json_sample s;
    struct dj_parse_json_integer       value;
    int32_t                            status = -1;
    uint32_t                           root;
    uint32_t                           settings;
    uint32_t                           first;

    d_tests_json_sample_read(&s, d_tests_json_sample_djinterp_help,
                             d_tests_json_sample_djinterp_help_size);
    root     = d_parse_json_tree_root(&s.tree);
    settings = d_parse_json_tree_member(&s.tree, root, "settings", 8u);
    first    = d_parse_json_tree_element(&s.tree, settings, 0u);

    D_TEST_REQUIRE( s.read && (s.run.sink.count == 0u) &&
                    (d_tests_json_count_of(&s.tree, root) == 10u) &&
                    (strcmp(d_parse_json_tree_name(&s.tree,
                                s.nodes[root].first, NULL), "format") == 0) &&
                    d_tests_json_text_is(&s.tree,
                        d_parse_json_tree_member(&s.tree, root, "format", 6u),
                        "djinterp.help/1.0") );
    D_TEST_REQUIRE( (d_tests_json_count_of(&s.tree, settings) == 64u) &&
                    (d_tests_json_count_of(&s.tree,
                         d_parse_json_tree_member(&s.tree, root, "djins",
                                                  5u)) == 5u) &&
                    (d_tests_json_count_of(&s.tree,
                         d_parse_json_tree_member(&s.tree, root, "reserved",
                                                  8u)) == 9u) );
    D_TEST_REQUIRE( (d_parse_json_tree_integer(&s.tree,
                         d_parse_json_tree_member(&s.tree,
                             d_parse_json_tree_element(&s.tree,
                                 d_parse_json_tree_member(&s.tree, root,
                                     "exit_statuses", 13u), 2u),
                             "status", 6u),
                         &value) == (int)D_PARSE_JSON_INTEGER_EXACT) &&
                    d_parse_json_integer_i32(&value, &status) &&
                    (status == 2) );
    D_TEST_REQUIRE( d_tests_json_is_null(&s.tree,
                        d_parse_json_tree_member(&s.tree, first, "default",
                                                 7u)) &&
                    (d_parse_json_tree_member(&s.tree, first, "range", 5u) ==
                     D_PARSE_JSON_NO_NODE) );
    D_TEST_REQUIRE( (d_parse_json_tree_integer(&s.tree,
                         d_parse_json_tree_member(&s.tree,
                             d_tests_json_setting(&s.tree, settings,
                                                  "parse.expr_max_depth"),
                             "default", 7u),
                         &value) == (int)D_PARSE_JSON_INTEGER_EXACT) &&
                    (value.low == 1000u) && (value.high == 0u) );

    return true;
}

/*
d_tests_json_samples_set
  A command's description.
  Tests the following:
  - it is JSON, read with nothing reported
  - its command is `set`, at the path `djinterp set`
  - its settings are the program's 64
*/
bool
d_tests_json_samples_set(void)
{
    static struct dj_tests_json_sample s;
    uint32_t                           root;
    uint32_t                           command;

    d_tests_json_sample_read(&s, d_tests_json_sample_djinterp_set_help,
                             d_tests_json_sample_djinterp_set_help_size);
    root    = d_parse_json_tree_root(&s.tree);
    command = d_parse_json_tree_member(&s.tree, root, "command", 7u);

    D_TEST_REQUIRE( s.read && (s.run.sink.count == 0u) &&
                    d_tests_json_text_is(&s.tree,
                        d_parse_json_tree_member(&s.tree, command, "name", 4u),
                        "set") &&
                    d_tests_json_text_is(&s.tree,
                        d_parse_json_tree_member(&s.tree, command, "path", 4u),
                        "djinterp set") &&
                    (d_tests_json_count_of(&s.tree,
                         d_parse_json_tree_member(&s.tree, root, "settings",
                                                  8u)) == 64u) );

    return true;
}
