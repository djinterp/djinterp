/*******************************************************************************
* djinterp [parse.json]                                        json_tests_tree.c
*
* The JSON reader's suite, block "tree": the tree built over the events,
* its shape, its lookups and spans, a name given twice, and its storage.
*
*
* path:      /tests/djinterp/modules/parse/c/json/json_tests_tree.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.01
*                                                            revised: 2026.12.07
*******************************************************************************/
#include "./json_tests.h"  // corresponding header


// dj_tests_json_built
//   struct: a run and a tree on its own storage.
struct dj_tests_json_built
{
    struct dj_tests_json_run  run;
    struct dj_parse_json_tree tree;
    struct dj_parse_json_node nodes[64];
    char                      text[1024];
    bool                      read;
};

/**
 * @brief Reads a text into a tree on the record's storage.
 *
 * @param[out] _b        receives the tree, its storage, and what the reading
 *                       reported.
 * @param[in]  _text     the text, terminated.
 * @param[in]  _options  D_PARSE_JSON_OPT_* bits.
 */
static void
d_tests_json_build(
    struct dj_tests_json_built* _b,
    const char*                 _text,
    unsigned                    _options
)
{
    d_tests_json_open(&_b->run,
                      _text,
                      strlen(_text),
                      _options,
                      false);
    d_parse_json_tree_init(&_b->tree,
                           _b->nodes,
                           64u,
                           _b->text,
                           (uint32_t)sizeof(_b->text));
    _b->read = d_parse_json_tree_read(&_b->tree,
                                      &_b->run.reader);

    return;
}

/**
 * @brief A node's kind, or 0 for an index that names none.
 *
 * @param[in] _tree   the tree.
 * @param[in] _index  the node's index.
 * @return its D_PARSE_JSON_* kind, or 0.
 */
static int
d_tests_json_kind_of(
    const struct dj_parse_json_tree* _tree,
    uint32_t                         _index
)
{
    const struct dj_parse_json_node* node = d_parse_json_tree_node(_tree,
                                                                   _index);

    return (node != NULL) ? (int)node->kind : 0;
}

/*
d_tests_json_tree_shape
  The tree's shape.
  Tests the following:
  - the root is the text's value; each child names its parent
  - a container's children are in the text's order, `count` of them
  - each value is of its kind
*/
bool
d_tests_json_tree_shape(void)
{
    static struct dj_tests_json_built b;
    uint32_t                          n = 0u;
    static const char* const          names[] = { "a", "b", "c" };

    d_tests_json_build(&b,
                       "{\"a\":1,\"b\":[true,false,null],\"c\":"
                       "{\"d\":\"x\"}}",
                       0u);
    const struct dj_parse_json_node* root =
        d_parse_json_tree_node(&b.tree,
                               d_parse_json_tree_root(&b.tree));

    D_TEST_REQUIRE( (b.read)                                             &&
                    (root != NULL)                                       &&
                    (root->kind == (uint8_t)D_PARSE_JSON_OBJECT)         &&
                    (root->count == 3u)                                  &&
                    (root->parent == D_PARSE_JSON_NO_NODE)               &&
                    ((b.tree.flags & D_PARSE_JSON_TREE_COMPLETE) != 0u)  &&
                    (b.tree.count == 8u) );

    // each member of the root, its name and kind
    for (uint32_t i = root->first;
         i != D_PARSE_JSON_NO_NODE;
         i = b.nodes[i].next)
    {
        const char* name = d_parse_json_tree_name(&b.tree,
                                                  i,
                                                  NULL);

        D_TEST_REQUIRE( (n < 3u)                 &&
                        (name != NULL)           &&
                        (strcmp(name,
                                names[n]) == 0)  &&
                        (b.nodes[i].parent ==
                         d_parse_json_tree_root(&b.tree)) );
        n += 1u;
    }

    D_TEST_REQUIRE( n == 3u );

    const struct dj_parse_json_node* array =
        d_parse_json_tree_node(&b.tree,
                               b.nodes[root->first].next);
    D_TEST_REQUIRE( (array != NULL)                               &&
                    (array->kind == (uint8_t)D_PARSE_JSON_ARRAY)  &&
                    (array->count == 3u)                          &&
                    (d_tests_json_kind_of(&b.tree,
                                          array->first) ==
                     (int)D_PARSE_JSON_TRUE)                      &&
                    (d_tests_json_kind_of(&b.tree,
                                          b.nodes[array->first].next) ==
                     (int)D_PARSE_JSON_FALSE) );

    return true;
}

/*
d_tests_json_tree_lookup
  Finding values.
  Tests the following:
  - a member by its name, decoded; a name not there is no node
  - a member that is null is a node, a missing member is none
  - an element by its place; a place past the end is no node
  - a string's text, a number's spelling and its integer
*/
bool
d_tests_json_tree_lookup(void)
{
    static struct dj_tests_json_built b;
    struct dj_parse_json_integer      value = {0};
    uint32_t                          size = 0u;

    d_tests_json_build(&b,
                       "{\"n\":null,\"tab\\t\":\"x\\u00e9\","
                       "\"list\":[10,\"y\",-7e1]}",
                       0u);
    const uint32_t root = d_parse_json_tree_root(&b.tree);
    const uint32_t list = d_parse_json_tree_member(&b.tree,
                                                   root,
                                                   "list",
                                                   4u);

    D_TEST_REQUIRE( (b.read)                  &&
                    (d_tests_json_kind_of(&b.tree,
                                          d_parse_json_tree_member(&b.tree,
                                                                   root,
                                                                   "n",
                                                                   1u)) ==
                     (int)D_PARSE_JSON_NULL)  &&
                    (d_parse_json_tree_member(&b.tree,
                                              root,
                                              "m",
                                              1u) ==
                     D_PARSE_JSON_NO_NODE)    &&
                    (d_parse_json_tree_member(&b.tree,
                                              list,
                                              "n",
                                              1u) ==
                     D_PARSE_JSON_NO_NODE) );

    const char* text = d_parse_json_tree_text(&b.tree,
                                              d_parse_json_tree_member(&b.tree,
                                                                       root,
                                                                       "tab\t",
                                                                       4u),
                                              &size);
    D_TEST_REQUIRE( (text != NULL)  &&
                    (size == 3u)    &&
                    (strcmp(text,
                            "x\xC3\xA9") == 0) );

    const uint32_t second = d_parse_json_tree_element(&b.tree,
                                                      list,
                                                      1u);
    const uint32_t third  = d_parse_json_tree_element(&b.tree,
                                                      list,
                                                      2u);

    D_TEST_REQUIRE( (d_parse_json_tree_element(&b.tree,
                                               list,
                                               3u) ==
                     D_PARSE_JSON_NO_NODE)  &&
                    (d_parse_json_tree_element(&b.tree,
                                               root,
                                               0u) ==
                     D_PARSE_JSON_NO_NODE)  &&
                    (strcmp(d_parse_json_tree_text(&b.tree,
                                                   second,
                                                   NULL),
                            "y") == 0) );

    D_TEST_REQUIRE( (d_parse_json_tree_integer(&b.tree,
                                               third,
                                               &value) ==
                     (int)D_PARSE_JSON_INTEGER_EXACT)  &&
                    (value.low == 70u)                 &&
                    (value.negative == 1u)             &&
                    (d_parse_json_tree_integer(&b.tree,
                                               second,
                                               &value) ==
                     (int)D_PARSE_JSON_INTEGER_MALFORMED) );

    return true;
}

/*
d_tests_json_tree_spans
  Where values are.
  Tests the following:
  - a container spans from its opening bracket to its closing one
  - a member keeps its name's span, quotes included
  - a value that is no member has no name
*/
bool
d_tests_json_tree_spans(void)
{
    static struct dj_tests_json_built b;

    d_tests_json_build(&b,
                       "{\n  \"k\": [1,\n    2]\n}",
                       0u);
    const struct dj_parse_json_node* root =
        d_parse_json_tree_node(&b.tree,
                               d_parse_json_tree_root(&b.tree));
    const struct dj_parse_json_node* inner =
        d_parse_json_tree_node(&b.tree,
                               root->first);

    D_TEST_REQUIRE( (b.read)                    &&
                    (d_tests_json_span_is(&root->span,
                                          0u,
                                          21u,
                                          1u,
                                          1u))  &&
                    (d_tests_json_span_is(&inner->span,
                                          9u,
                                          10u,
                                          2u,
                                          8u))  &&
                    (d_tests_json_span_is(&inner->name_span,
                                          4u,
                                          3u,
                                          2u,
                                          3u))  &&
                    (d_parse_json_tree_name(&b.tree,
                                            d_parse_json_tree_root(&b.tree),
                                            NULL) == NULL) );

    return true;
}

/*
d_tests_json_tree_duplicates
  A name given twice in one object.
  Tests the following:
  - a warning at the second, and a note continuing it at the first
  - both members are kept, the second flagged; the lookup finds the first
  - under I-JSON it is an error, and the tree's read fails
  - the same name in two objects is no duplicate
*/
bool
d_tests_json_tree_duplicates(void)
{
    static struct dj_tests_json_built b;
    struct dj_parse_json_integer      value = {0};

    d_tests_json_build(&b,
                       "{\"a\":1,\"b\":2,\"a\":3}",
                       0u);
    const uint32_t root = d_parse_json_tree_root(&b.tree);

    D_TEST_REQUIRE( (b.read)                                            &&
                    (b.run.sink.count == 2u)                            &&
                    (d_tests_json_diag_is(&b.run,
                                          0u,
                                          D_PARSE_JSON_DIAG_DUPLICATE,
                                          (int)D_PARSE_SEVERITY_WARNING,
                                          1u,
                                          14u))                         &&
                    (d_tests_json_diag_is(&b.run,
                                          1u,
                                          D_PARSE_JSON_DIAG_FIRST_NAMED,
                                          (int)D_PARSE_SEVERITY_NOTE,
                                          1u,
                                          2u))                          &&
                    ((b.run.items[1].flags &
                      D_PARSE_DIAG_FLAG_CONTINUATION) != 0u)            &&
                    (d_tests_json_message_is(&b.run,
                                             0u,
                                             "'a' names a second member of one "
                                             "object; both are kept"))  &&
                    (d_tests_json_message_is(&b.run,
                                             1u,
                                             "'a' named its first member "
                                             "here")) );
    const uint32_t first = d_parse_json_tree_member(&b.tree,
                                                    root,
                                                    "a",
                                                    1u);

    D_TEST_REQUIRE( (b.nodes[root].count == 3u)                               &&
                    (d_parse_json_tree_integer(&b.tree,
                                               first,
                                               &value) ==
                     (int)D_PARSE_JSON_INTEGER_EXACT)                         &&
                    (value.low == 1u)                                         &&
                    ((b.nodes[3].flags & D_PARSE_JSON_FLAG_DUPLICATE) != 0u)  &&
                    ((b.nodes[1].flags & D_PARSE_JSON_FLAG_DUPLICATE) == 0u) );

    d_tests_json_build(&b,
                       "{\"a\":1,\"a\":2}",
                       D_PARSE_JSON_OPT_IJSON);
    D_TEST_REQUIRE( (!b.read)                                            &&
                    ((b.tree.flags & D_PARSE_JSON_TREE_COMPLETE) != 0u)  &&
                    (d_tests_json_diag_is(&b.run,
                                          0u,
                                          D_PARSE_JSON_DIAG_DUPLICATE_REFUSED,
                                          (int)D_PARSE_SEVERITY_ERROR,
                                          1u,
                                          8u)) );

    d_tests_json_build(&b,
                       "[{\"a\":1},{\"a\":2,\"b\":{\"a\":3}}]",
                       D_PARSE_JSON_OPT_IJSON);
    D_TEST_REQUIRE( (b.read) &&
                    (b.run.sink.count == 0u) );

    return true;
}

/*
d_tests_json_tree_storage
  The tree's storage.
  Tests the following:
  - caller storage that fills is reported once, and fails the tree
  - text that does not fit is reported as the text's
  - the heap's storage grows past its first sizes, where it is compiled
*/
bool
d_tests_json_tree_storage(void)
{
    struct dj_tests_json_run  run = {0};
    struct dj_parse_json_tree tree = {0};
    struct dj_parse_json_node nodes[2] = {0};
    char                      text[4] = {0};

    d_tests_json_open(&run,
                      "[1,2,3]",
                      7u,
                      0u,
                      false);
    d_parse_json_tree_init(&tree,
                           nodes,
                           2u,
                           text,
                           sizeof(text));
    D_TEST_REQUIRE( (!d_parse_json_tree_read(&tree,
                                             &run.reader))           &&
                    ((tree.flags & D_PARSE_JSON_TREE_FAILED) != 0u)  &&
                    (run.sink.count == 1u)                           &&
                    (d_tests_json_diag_is(&run,
                                          0u,
                                          D_PARSE_JSON_DIAG_STORAGE,
                                          (int)D_PARSE_SEVERITY_FATAL,
                                          1u,
                                          4u))                       &&
                    (d_tests_json_message_is(&run,
                                             0u,
                                             "the tree's storage for nodes is "
                                             "full")) );

    d_tests_json_open(&run,
                      "[\"abcd\"]",
                      8u,
                      0u,
                      false);
    d_parse_json_tree_init(&tree,
                           nodes,
                           2u,
                           text,
                           sizeof(text));
    D_TEST_REQUIRE( (!d_parse_json_tree_read(&tree,
                                             &run.reader)) &&
                    (d_tests_json_message_is(&run,
                                             0u,
                                             "the tree's storage for text is "
                                             "full")) );

#if (D_INTERNAL_PARSE_JSON_HEAP == 1)
    {
        static char text_in[4096];
        size_t      at = 0u;

        // 300 strings of ten bytes: past 64 nodes and 1024 bytes of text
        text_in[at++] = '[';

        // three hundred strings, comma-separated
        for (uint32_t i = 0u; i < 300u; ++i)
        {
            memcpy(text_in + at,
                   (i == 0u) ? "\"abcdefgh\"" : ",\"abcdefgh\"",
                   (i == 0u) ? 10u : 11u);
            at += (i == 0u) ? 10u : 11u;
        }

        text_in[at++] = ']';
        d_tests_json_open(&run,
                          text_in,
                          at,
                          0u,
                          false);
        D_TEST_REQUIRE( (d_parse_json_tree_init_heap(&tree))   &&
                        (d_parse_json_tree_read(&tree,
                                                &run.reader))  &&
                        (tree.count == 301u)                   &&
                        (tree.nodes[tree.root].count == 300u)  &&
                        (strcmp(d_parse_json_tree_text(&tree,
                                                       300u,
                                                       NULL),
                                "abcdefgh") == 0) );
        d_parse_json_tree_release(&tree);
        D_TEST_REQUIRE( (tree.nodes == NULL) &&
                        (tree.count == 0u) );
    }
#endif  // D_INTERNAL_PARSE_JSON_HEAP

    return true;
}
