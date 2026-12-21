/*******************************************************************************
* djinterp [container]                                     graph_tests_fixture.c
*
* The graph suite's fixtures: the counting hooks, the graphs the tests build,
* and the visitor that logs a search.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/graph/graph_tests_fixture.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "./graph_tests.h"  // corresponding header

// std
#include <string.h>  // memcpy


//==============================================================================
// 1.  FILE-LOCAL DEFINITIONS
//==============================================================================

/**
 * @brief Appends a character to a log, where it has room.
 *
 * @param[in,out] _log        the log.
 * @param[in]     _character  the character.
 */
static
void
d_tests_graph_log_char(
    struct dj_tests_graph_log* _log,
    char                       _character
)
{
    // one place is kept for the terminator
    if ((_log->length + 1u) < D_TESTS_GRAPH_LOG_ROOM)
    {
        _log->text[_log->length] = _character;
        _log->length            += 1u;
        _log->text[_log->length] = '\0';
    }

    return;
}

/**
 * @brief Appends a number, in decimal, to a log.
 *
 * @param[in,out] _log     the log.
 * @param[in]     _number  the number.
 */
static
void
d_tests_graph_log_number(
    struct dj_tests_graph_log* _log,
    size_t                     _number
)
{
    char   digits[24] = { '\0' };
    size_t count      = 0u;
    size_t number     = _number;

    // the digits, least significant first
    do
    {
        digits[count] = (char)('0' + (int)(number % 10u));
        count        += 1u;
        number       /= 10u;
    } while (number > 0u);

    // most significant first
    while (count > 0u)
    {
        count -= 1u;
        d_tests_graph_log_char(_log,
                               digits[count]);
    }

    return;
}

/**
 * @brief Starts an entry: a space before every entry but the first.
 *
 * @param[in,out] _log  the log.
 * @return `true` to go on; `false` once the visitor's calls reach the stop.
 */
static
bool
d_tests_graph_log_entry(
    struct dj_tests_graph_log* _log
)
{
    // entries are separated by one space
    if (_log->length > 0u)
    {
        d_tests_graph_log_char(_log,
                               ' ');
    }

    _log->calls += 1u;

    return ( (_log->stop_after == 0u) ||
             (_log->calls < _log->stop_after) );
}

/**
 * @brief The visitor's discovery call: "+v@d".
 *
 * @param[in] _graph    the graph; unread.
 * @param[in] _vertex   the vertex.
 * @param[in] _depth    its depth.
 * @param[in] _context  the log.
 * @return `true` to go on; `false` at the stop.
 */
static
bool
d_tests_graph_log_discover(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _vertex,
    size_t                    _depth,
    void*                     _context
)
{
    struct dj_tests_graph_log* log   = (struct dj_tests_graph_log*)_context;
    const bool                 going = d_tests_graph_log_entry(log);

    (void)_graph;

    d_tests_graph_log_char(log,
                           '+');
    d_tests_graph_log_number(log,
                             (size_t)_vertex.index);
    d_tests_graph_log_char(log,
                           '@');
    d_tests_graph_log_number(log,
                             _depth);

    return going;
}

/**
 * @brief The visitor's finishing call: "-v".
 *
 * @param[in] _graph    the graph; unread.
 * @param[in] _vertex   the vertex.
 * @param[in] _depth    its depth; unread.
 * @param[in] _context  the log.
 * @return `true` to go on; `false` at the stop.
 */
static
bool
d_tests_graph_log_finish(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _vertex,
    size_t                    _depth,
    void*                     _context
)
{
    struct dj_tests_graph_log* log   = (struct dj_tests_graph_log*)_context;
    const bool                 going = d_tests_graph_log_entry(log);

    (void)_graph;
    (void)_depth;

    d_tests_graph_log_char(log,
                           '-');
    d_tests_graph_log_number(log,
                             (size_t)_vertex.index);

    return going;
}

/**
 * @brief The visitor's edge call: "Ka>b", K the kind's letter.
 *
 * @param[in] _graph    the graph; unread.
 * @param[in] _edge     the edge; unread.
 * @param[in] _from     the vertex it was met from.
 * @param[in] _to       the vertex it leads to.
 * @param[in] _kind     what it is to the search.
 * @param[in] _context  the log.
 * @return `true` to go on; `false` at the stop.
 */
static
bool
d_tests_graph_log_edge(
    const struct dj_graph*    _graph,
    struct dj_graph_edge_id   _edge,
    struct dj_graph_vertex_id _from,
    struct dj_graph_vertex_id _to,
    enum dj_graph_edge_kind   _kind,
    void*                     _context
)
{
    struct dj_tests_graph_log* log     = (struct dj_tests_graph_log*)_context;
    const bool                 going   = d_tests_graph_log_entry(log);
    const char*                letters = "TBFCN";

    (void)_graph;
    (void)_edge;

    d_tests_graph_log_char(log,
                           letters[(size_t)_kind]);
    d_tests_graph_log_number(log,
                             (size_t)_from.index);
    d_tests_graph_log_char(log,
                           '>');
    d_tests_graph_log_number(log,
                             (size_t)_to.index);

    return going;
}


//==============================================================================
// 2.  FIXTURES
//==============================================================================

/*
d_tests_graph_drop
  Counts, and sums the ints, so a test can tell which payloads were dropped.
*/
void
d_tests_graph_drop(
    void* _payload,
    void* _context
)
{
    struct dj_tests_graph_tally* tally = (struct dj_tests_graph_tally*)_context;
    int                          value = 0;

    memcpy(&value,
           _payload,
           sizeof(int));
    tally->drops   += 1;
    tally->dropped += value;

    return;
}

/*
d_tests_graph_copy
  Counts first, so the copy that fails is counted too.
*/
bool
d_tests_graph_copy(
    void*       _destination,
    const void* _source,
    void*       _context
)
{
    struct dj_tests_graph_tally* tally = (struct dj_tests_graph_tally*)_context;

    tally->copies += 1;

    // the copy chosen to fail leaves its destination untouched
    if (tally->copies == tally->fail_at)
    {
        return false;
    }

    memcpy(_destination,
           _source,
           sizeof(int));

    return true;
}

/*
d_tests_graph_make
  The options' defaults, with the kind and sizes given.
*/
struct dj_graph*
d_tests_graph_make(
    unsigned int _flags,
    size_t       _vertex_size,
    size_t       _edge_size
)
{
    struct dj_graph_options options = { 0u, 0u, 0u, NULL, NULL, NULL, NULL,
                                        NULL };
    struct dj_graph*        graph   = NULL;

    d_graph_options_init(&options);
    options.flags       = _flags;
    options.vertex_size = _vertex_size;
    options.edge_size   = _edge_size;

    // a graph the options refuse is no graph
    if (d_container_failed(d_graph_new(&options,
                                       &graph)))
    {
        return NULL;
    }

    return graph;
}

/*
d_tests_graph_weighted
  Each vertex carries its number, each edge its weight.
*/
struct dj_graph*
d_tests_graph_weighted(
    struct dj_graph_vertex_id _vertices[6],
    struct dj_graph_edge_id   _edges[6]
)
{
    static const int    from[6]   = { 0, 0, 2, 1, 2, 3 };
    static const int    to[6]     = { 1, 2, 1, 3, 3, 4 };
    static const double weight[6] = { 4.0, 1.0, 2.0, 1.0, 5.0, 3.0 };
    struct dj_graph*    graph     = d_tests_graph_make(D_GRAPH_FLAG_DIRECTED,
                                                       sizeof(int),
                                                       sizeof(double));

    // no graph, nothing to fill
    if (!graph)
    {
        return NULL;
    }

    // the vertices, carrying 0 to 5
    for (int at = 0; at < 6; ++at)
    {
        if (d_container_failed(d_graph_add_vertex(graph,
                                                  &at,
                                                  &_vertices[at])))
        {
            d_graph_free(graph);

            return NULL;
        }
    }

    // the edges, carrying their weights
    for (int at = 0; at < 6; ++at)
    {
        if (d_container_failed(d_graph_add_edge(graph,
                                                _vertices[from[at]],
                                                _vertices[to[at]],
                                                &weight[at],
                                                &_edges[at])))
        {
            d_graph_free(graph);

            return NULL;
        }
    }

    return graph;
}

/*
d_tests_graph_log_visitor
  The log is emptied, its stop kept.
*/
struct dj_graph_visitor
d_tests_graph_log_visitor(
    struct dj_tests_graph_log* _log
)
{
    const struct dj_graph_visitor visitor = { d_tests_graph_log_discover,
                                              d_tests_graph_log_finish,
                                              d_tests_graph_log_edge,
                                              _log };

    _log->text[0] = '\0';
    _log->length  = 0u;
    _log->calls   = 0u;

    return visitor;
}
