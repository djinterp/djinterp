/*******************************************************************************
* djinterp [parse.json]                                     json_tests_samples.c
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
*                                                            revised: 2026.12.07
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

/**
 * @brief Reads a sample into the record's tree.
 *
 * @param[out] _s      the record: its reader, its tree and whether it read.
 * @param[in]  _bytes  the sample's bytes.
 * @param[in]  _size   how many there are.
 */
static void
d_tests_json_sample_read(
    struct dj_tests_json_sample* _s,
    const unsigned char*         _bytes,
    size_t                       _size
)
{
    d_tests_json_open(&_s->run,
                      (const char*)_bytes,
                      _size,
                      0u,
                      false);
    d_parse_json_tree_init(&_s->tree,
                           _s->nodes,
                           4096u,
                           _s->text,
                           (uint32_t)sizeof(_s->text));
    _s->read = d_parse_json_tree_read(&_s->tree,
                                      &_s->run.reader);

    return;
}

/**
 * @brief Whether a node is a string of this text.
 *
 * @param[in] _tree   the tree read.
 * @param[in] _index  the node; may be D_PARSE_JSON_NO_NODE.
 * @param[in] _text   the text it should hold.
 * @return true when the node is a string equal to `_text`.
 */
static bool
d_tests_json_text_is(
    const struct dj_parse_json_tree* _tree,
    uint32_t                         _index,
    const char*                      _text
)
{
    const char* text = d_parse_json_tree_text(_tree,
                                              _index,
                                              NULL);

    return ( (text != NULL) &&
             (strcmp(text,
                     _text) == 0) );
}

/**
 * @brief A container's count.
 *
 * @param[in] _tree   the tree read.
 * @param[in] _index  the node; may be D_PARSE_JSON_NO_NODE.
 * @return its count, or 0xFFFFFFFF for an index that names no node.
 */
static uint32_t
d_tests_json_count_of(
    const struct dj_parse_json_tree* _tree,
    uint32_t                         _index
)
{
    const struct dj_parse_json_node* node = d_parse_json_tree_node(_tree,
                                                                   _index);

    return (node != NULL) ? node->count : 0xFFFFFFFFu;
}

/**
 * @brief Whether a node is there and is null.
 *
 * @param[in] _tree   the tree read.
 * @param[in] _index  the node; may be D_PARSE_JSON_NO_NODE.
 * @return true when the node is a null.
 */
static bool
d_tests_json_is_null(
    const struct dj_parse_json_tree* _tree,
    uint32_t                         _index
)
{
    const struct dj_parse_json_node* node = d_parse_json_tree_node(_tree,
                                                                   _index);

    return ( (node != NULL) &&
             (node->kind == (uint8_t)D_PARSE_JSON_NULL) );
}

/**
 * @brief An object's member by name, the name's length counted.
 *
 * @param[in] _tree    the tree read.
 * @param[in] _object  the object; may be D_PARSE_JSON_NO_NODE.
 * @param[in] _name    the member's name.
 * @return the member, or D_PARSE_JSON_NO_NODE when there is none.
 */
static uint32_t
d_tests_json_at(
    const struct dj_parse_json_tree* _tree,
    uint32_t                         _object,
    const char*                      _name
)
{
    return d_parse_json_tree_member(_tree,
                                    _object,
                                    _name,
                                    (uint32_t)strlen(_name));
}

/**
 * @brief The setting of a name among a description's settings.
 *
 * @param[in] _tree      the tree read.
 * @param[in] _settings  the description's array of settings.
 * @param[in] _name      the setting's name.
 * @return the setting, or D_PARSE_JSON_NO_NODE when there is none.
 */
static uint32_t
d_tests_json_setting(
    const struct dj_parse_json_tree* _tree,
    uint32_t                         _settings,
    const char*                      _name
)
{
    const struct dj_parse_json_node* list = d_parse_json_tree_node(_tree,
                                                                   _settings);

    // each setting, by its name
    for (uint32_t i = (list != NULL) ? list->first : D_PARSE_JSON_NO_NODE;
         i != D_PARSE_JSON_NO_NODE;
         i = _tree->nodes[i].next)
    {
        // the setting of the name asked for
        if (d_tests_json_text_is(_tree,
                                 d_tests_json_at(_tree,
                                                 i,
                                                 "name"),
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

    d_tests_json_sample_read(&s,
                             d_tests_json_sample_djinterp_help,
                             d_tests_json_sample_djinterp_help_size);

    // it reads, with nothing reported, as ten members
    const uint32_t root = d_parse_json_tree_root(&s.tree);

    D_TEST_REQUIRE( (s.read)                  &&
                    (s.run.sink.count == 0u)  &&
                    (d_tests_json_count_of(&s.tree,
                                           root) == 10u) );

    // the first of them is the format, which names this one
    const char* const first_name = d_parse_json_tree_name(&s.tree,
                                                          s.nodes[root].first,
                                                          NULL);
    const uint32_t    format     = d_tests_json_at(&s.tree,
                                                   root,
                                                   "format");

    D_TEST_REQUIRE( (strcmp(first_name,
                            "format") == 0) &&
                    (d_tests_json_text_is(&s.tree,
                                          format,
                                          "djinterp.help/1.0")) );

    // 64 settings, 5 djins and 9 reserved names
    const uint32_t settings = d_tests_json_at(&s.tree,
                                              root,
                                              "settings");
    const uint32_t djins    = d_tests_json_at(&s.tree,
                                              root,
                                              "djins");
    const uint32_t reserved = d_tests_json_at(&s.tree,
                                              root,
                                              "reserved");

    D_TEST_REQUIRE( (d_tests_json_count_of(&s.tree,
                                           settings) == 64u)  &&
                    (d_tests_json_count_of(&s.tree,
                                           djins) == 5u)      &&
                    (d_tests_json_count_of(&s.tree,
                                           reserved) == 9u) );

    // the third exit status's status is the exact integer 2
    const uint32_t               exits  = d_tests_json_at(&s.tree,
                                                          root,
                                                          "exit_statuses");
    const uint32_t               third  = d_parse_json_tree_element(&s.tree,
                                                                    exits,
                                                                    2u);
    const uint32_t               code   = d_tests_json_at(&s.tree,
                                                          third,
                                                          "status");
    struct dj_parse_json_integer value  = {0};
    int32_t                      status = -1;

    D_TEST_REQUIRE( (d_parse_json_tree_integer(&s.tree,
                                               code,
                                               &value) ==
                     (int)D_PARSE_JSON_INTEGER_EXACT)    &&
                    (d_parse_json_integer_i32(&value,
                                              &status))  &&
                    (status == 2) );

    // the first setting's default is null, and it gives no range
    const uint32_t first = d_parse_json_tree_element(&s.tree,
                                                     settings,
                                                     0u);

    D_TEST_REQUIRE( (d_tests_json_is_null(&s.tree,
                                          d_tests_json_at(&s.tree,
                                                          first,
                                                          "default"))) &&
                    (d_tests_json_at(&s.tree,
                                     first,
                                     "range") == D_PARSE_JSON_NO_NODE) );

    // parse.expr_max_depth's default is the exact integer 1000
    const uint32_t depth = d_tests_json_setting(&s.tree,
                                                settings,
                                                "parse.expr_max_depth");

    D_TEST_REQUIRE( (d_parse_json_tree_integer(&s.tree,
                                               d_tests_json_at(&s.tree,
                                                               depth,
                                                               "default"),
                                               &value) ==
                     (int)D_PARSE_JSON_INTEGER_EXACT)  &&
                    (value.low == 1000u)               &&
                    (value.high == 0u) );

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

    d_tests_json_sample_read(&s,
                             d_tests_json_sample_djinterp_set_help,
                             d_tests_json_sample_djinterp_set_help_size);

    // it reads, with nothing reported, its command `set` at its path
    const uint32_t root    = d_parse_json_tree_root(&s.tree);
    const uint32_t command = d_tests_json_at(&s.tree,
                                             root,
                                             "command");

    D_TEST_REQUIRE( (s.read)                                &&
                    (s.run.sink.count == 0u)                &&
                    (d_tests_json_text_is(&s.tree,
                                          d_tests_json_at(&s.tree,
                                                          command,
                                                          "name"),
                                          "set"))           &&
                    (d_tests_json_text_is(&s.tree,
                                          d_tests_json_at(&s.tree,
                                                          command,
                                                          "path"),
                                          "djinterp set"))  &&
                    (d_tests_json_count_of(&s.tree,
                                           d_tests_json_at(&s.tree,
                                                           root,
                                                           "settings")) ==
                     64u) );

    return true;
}
