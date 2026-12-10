/*******************************************************************************
* djinterp [c][functional]                                           extractor.c
*
* TBA
*
*
* path:      /src/djinterp/c/functional/extractor.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.06
*******************************************************************************/
#include "../../../../inc/djinterp/c/functional/extractor.h"  // corresponding header


/*
d_extractor_make
  Binds a projection to its context so the pair travels as one value.
*/
struct dj_extractor
d_extractor_make(
    fn_transformer _project,
    void*          _context
)
{
    struct dj_extractor extractor = {0};

    extractor.project = _project;
    extractor.context = _context;

    return extractor;
}

/*
d_extractor_is_valid
  Reports whether an extractor carries a projection.
*/
bool
d_extractor_is_valid(
    const struct dj_extractor* _extractor
)
{
    // a NULL extractor is not valid
    if (!_extractor)
    {
        return false;
    }

    return (_extractor->project != NULL);
}

/*
d_extract
  Applies a projection.
*/
bool
d_extract(
    const struct dj_extractor* _extractor,
    const void*                _source,
    void*                      _target
)
{
    // an unusable request projects nothing
    if ( (!d_extractor_is_valid(_extractor)) ||
         (!_source)                          ||
         (!_target)                          )
    {
        return false;
    }

    return _extractor->project(_source,
                               _target,
                               _extractor->context);
}

/*
d_extractor_chain_init
  Composes two projections into `Source -> Mid -> Target`.
*/
bool
d_extractor_chain_init(
    struct dj_extractor_chain* _chain,
    struct dj_extractor        _first,
    struct dj_extractor        _second,
    void*                      _scratch
)
{
    // an unusable request leaves the chain untouched
    if ( (!_chain)                          ||
         (!_scratch)                        ||
         (!d_extractor_is_valid(&_first))   ||
         (!d_extractor_is_valid(&_second))  )
    {
        return false;
    }

    _chain->first   = _first;
    _chain->second  = _second;
    _chain->scratch = _scratch;

    return true;
}

/*
d_extractor_chain_apply
  Runs a composed projection. Deliberately shaped as an `fn_transformer`, so a
chain is itself usable anywhere a single projection is - which is what makes
composition associative in practice rather than only on paper.
*/
bool
d_extractor_chain_apply(
    const void* _source,
    void*       _target,
    void*       _chain
)
{

    // an unusable chain projects nothing
    if (!_chain)
    {
        return false;
    }

    struct dj_extractor_chain* chain = (struct dj_extractor_chain*)_chain;

    // the first projection must land before the second can read it
    if (!d_extract(&chain->first,
                   _source,
                   chain->scratch))
    {
        return false;
    }

    return d_extract(&chain->second,
                     chain->scratch,
                     _target);
}

/*
d_contramap_predicate_init
  Binds a predicate over `Target` to a projection, giving a predicate over
`Source`.
*/
bool
d_contramap_predicate_init(
    struct dj_contramap_predicate* _binding,
    struct dj_extractor            _extract,
    fn_predicate                   _predicate,
    void*                          _context,
    void*                          _scratch
)
{
    // an unusable request leaves the binding untouched
    if ( (!_binding)                          ||
         (!_predicate)                        ||
         (!_scratch)                          ||
         (!d_extractor_is_valid(&_extract))   )
    {
        return false;
    }

    _binding->extract   = _extract;
    _binding->predicate = _predicate;
    _binding->context   = _context;
    _binding->scratch   = _scratch;

    return true;
}

/*
d_contramap_test
  The contravariantly mapped predicate. Its signature IS `fn_predicate`, with
the binding travelling as the context, so it drops into `d_transducer_filter`,
`d_reducer_any` or anything else taking a predicate with no new overloads.
*/
bool
d_contramap_test(
    const void* _element,
    void*       _binding
)
{

    // an unusable binding admits nothing
    if (!_binding)
    {
        return false;
    }

    struct dj_contramap_predicate* binding =
        (struct dj_contramap_predicate*)_binding;

    // a value whose feature cannot be read cannot satisfy a test on it
    if (!d_extract(&binding->extract,
                   _element,
                   binding->scratch))
    {
        return false;
    }

    return binding->predicate(binding->scratch,
                              binding->context);
}

/*
d_contramap_comparator_init
  Binds an ordering over `Target` to a projection, giving an ordering over
`Source` - which is what `sort_by_key` is.
*/
bool
d_contramap_comparator_init(
    struct dj_contramap_comparator* _binding,
    struct dj_extractor             _extract,
    fn_binary_predicate             _precedes,
    void*                           _context,
    void*                           _left,
    void*                           _right
)
{
    // two distinct slots are required, since both operands are projected
    if ( (!_binding)                        ||
         (!_precedes)                       ||
         (!_left)                           ||
         (!_right)                          ||
         (_left == _right)                  ||
         (!d_extractor_is_valid(&_extract)) )
    {
        return false;
    }

    _binding->extract  = _extract;
    _binding->precedes = _precedes;
    _binding->context  = _context;
    _binding->left     = _left;
    _binding->right    = _right;

    return true;
}

/*
d_contramap_precedes
  The contravariantly mapped ordering. Its signature IS `fn_binary_predicate`,
so it drops straight into `d_sorted` and `d_is_sorted`.
*/
bool
d_contramap_precedes(
    const void* _left,
    const void* _right,
    void*       _binding
)
{

    // an unusable binding orders nothing
    if (!_binding)
    {
        return false;
    }

    struct dj_contramap_comparator* binding =
        (struct dj_contramap_comparator*)_binding;

    // both features must be readable for the comparison to mean anything
    if (!d_extract(&binding->extract,
                   _left,
                   binding->left))
    {
        return false;
    }

    if (!d_extract(&binding->extract,
                   _right,
                   binding->right))
    {
        return false;
    }

    return binding->precedes(binding->left,
                             binding->right,
                             binding->context);
}
