/*******************************************************************************
* djinterp [tools]                                    dawk_host_tests_fixtures.c
*
* The dawk host suite's fixtures: a sink that keeps what it is given, and a
* run that writes to one.
*
*
* path:      /tests/djinterp/tools/dawk/host/dawk_host_tests_fixtures.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.14
*******************************************************************************/
#include "./dawk_host_tests.h"  // corresponding header

// std
#include <string.h>  // memcpy, memcmp, memset, strlen, strstr


/*
d_tests_dawk_sink_write
  The sink's write: keeps the bytes, unless this write is one to refuse or
they do not fit.
*/
bool
d_tests_dawk_sink_write(
    void*       _user,
    const char* _text,
    size_t      _length
)
{
    struct dj_tests_dawk_sink* const sink = (struct dj_tests_dawk_sink*)_user;

    sink->writes++;

    // a test that asks for a refusal gets one, from that write on
    if ( (sink->refuse_from != 0u) &&
         (sink->writes >= sink->refuse_from) )
    {
        return false;
    }

    // bytes that do not fit are a failure of the test, not of the run
    if (_length > (sizeof(sink->bytes) - 1u - sink->length))
    {
        sink->overflowed = true;

        return false;
    }

    memcpy(&sink->bytes[sink->length],
           _text,
           _length);
    sink->length              += _length;
    sink->bytes[sink->length]  = '\0';

    return true;
}

/*
d_tests_dawk_sink_flush
  The sink's flush: counted, and failing when a test asks.
*/
bool
d_tests_dawk_sink_flush(
    void* _user
)
{
    struct dj_tests_dawk_sink* const sink = (struct dj_tests_dawk_sink*)_user;

    sink->flushes++;

    return !sink->flush_fails;
}

/*
d_tests_dawk_open
  The program is parsed, then run against the sink inside the run; a parse that
fails leaves nothing to close.
*/
bool
d_tests_dawk_open(
    struct dj_tests_dawk_run* _run,
    const char*               _source
)
{
    struct dj_awk_sink sink = {0};

    memset(_run,
           0,
           sizeof(*_run));

    _run->program = d_awk_parse(_source,
                                strlen(_source),
                                "test");

    // a program that does not compile
    if (_run->program == NULL)
    {
        return false;
    }

    _run->interp = d_awk_interp_new(_run->program);

    // no interpreter for it
    if (_run->interp == NULL)
    {
        d_tests_dawk_close(_run);

        return false;
    }

    sink.user  = &_run->out;
    sink.write = d_tests_dawk_sink_write;
    sink.flush = d_tests_dawk_sink_flush;

    if (!d_awk_interp_set_output(_run->interp,
                                 &sink))
    {
        d_tests_dawk_close(_run);

        return false;
    }

    return true;
}

/*
d_tests_dawk_close
  The interpreter, then the program; the sink owns nothing.
*/
void
d_tests_dawk_close(
    struct dj_tests_dawk_run* _run
)
{
    d_awk_interp_free(_run->interp);
    _run->interp = NULL;

    if (_run->program != NULL)
    {
        d_awk_program_free(_run->program);
        _run->program = NULL;
    }

    return;
}

/*
d_tests_dawk_wrote
  The sink's bytes, compared whole.
*/
bool
d_tests_dawk_wrote(
    const struct dj_tests_dawk_run* _run,
    const char*                     _expected
)
{
    const size_t length = strlen(_expected);

    return ( (!_run->out.overflowed)                           &&
             (_run->out.length == length)                      &&
             (memcmp(_run->out.bytes,
                     _expected,
                     length) == 0) );
}

/*
d_tests_dawk_error_has
  The interpreter's error text, searched.
*/
bool
d_tests_dawk_error_has(
    const struct dj_tests_dawk_run* _run,
    const char*                     _part
)
{
    const char* const error = d_awk_interp_error(_run->interp);

    return ( (error != NULL) &&
             (strstr(error,
                     _part) != NULL) );
}
