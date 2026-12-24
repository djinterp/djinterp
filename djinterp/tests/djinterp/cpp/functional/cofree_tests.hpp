/*******************************************************************************
* djinterp [functional]                                         cofree_tests.hpp
*
*   Declarations and shared fixtures for the cofree.hpp unit suite.  The
* individual tests_* predicates and their block-providers are defined per
* translation unit (one .cpp per like-group semantic section of the header);
* this head carries only what those files and the runner share.
*
*   cofree<F, A> needs an F that is a single-argument, registered Functor whose
* F<shared_ptr<cofree>> is default-constructible.  The fixture opt<T> - a
* maybe-like single-argument functor (0 or 1 child) - serves as that F, so
* cofree<opt, A> is a NON-EMPTY descending chain / stream: A :< just(...) :<
* ... :< nothing.  A linear F keeps the built trees easy to read back.
*
*   chain_to_vector walks such a linear chain into a std::vector so map / extend
* / unfold results can be compared by contents; the named functors (dbl / inc /
* show for heads; DHeadOfNode / DSuffixSum / suffix_len for whole sub-trees;
* DIdHead / DTimesTen / descend for unfold seeds; DSumAlg / DLenAlg / DMaxAlg /
* DJoinAlg as annotated_cata algebras) are named rather than lambdas so they may
* appear in trailing return types on every language floor.
*
*   Every predicate lives flat in djinterp::testing and returns true iff all of
* its checks pass.  Each section .cpp keeps its predicates file-local (internal
* linkage) and exposes exactly one block-provider, declared below.
*
*   SECTIONS (mirroring cofree.hpp's table of contents):
*     I.      the cofree type ............ cofree_tests_type.cpp
*     II.3a   cofree_map / functor_map ... cofree_tests_map.cpp
*     II.3b   cofree_extend / extend ..... cofree_tests_extend.cpp
*     II.3c   unfold_cofree .............. cofree_tests_unfold.cpp
*     III.    registration & protocol .... cofree_tests_protocol.cpp
*     IV-VI.  DEnvLayer / recursion ...... cofree_tests_recursion.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/cofree_tests.hpp
* link(s):   TBA
* author(s): djinterp DTest suite                            created: 2026.07.07
*                                                            revised: 2026.12.29
*******************************************************************************/

#ifndef DJINTERP_FUNCTIONAL_COFREE_TESTS_
#define DJINTERP_FUNCTIONAL_COFREE_TESTS_ 1

// std
#include <cstddef>  // std::size_t
#include <memory>  // std::shared_ptr
#include <string>  // std::string, std::to_string
#include <type_traits>  // std::true_type, std::decay
#include <utility>
#include <vector>  // std::vector
// djinterp
#include <djinterp/cpp/djinterp.hpp>  // framework root
#include <djinterp/cpp/functional/cofree.hpp>
#include <djinterp/modules/test/cpp/test_defaults.hpp>


NS_DJINTERP
NS_TESTING

///////////////////////////////////////////////////////////////////////////////
///                I.   FUNCTOR FIXTURE:  opt<T>  (the F layer)             ///
///////////////////////////////////////////////////////////////////////////////

// opt
//   fixture: a maybe-like single-argument functor - engaged (one child) or
// empty (leaf) - used as cofree's F.  Its empty state is what terminates a
// cofree chain.  Storage is a plain value; every T it is instantiated at here
// (a shared_ptr to a child cofree, or a scalar) is default-constructible.
template<typename _Type>
struct opt
{
    bool   m_has;
    _Type  m_val;

    opt()
        : m_has(false),
          m_val()
    {
    }

    opt(
        const _Type& _v
    )
        : m_has(true),
          m_val(_v)
    {
    }
};

///////////////////////////////////////////////////////////////////////////////
///                II.  CHAIN WALKER                                         ///
///////////////////////////////////////////////////////////////////////////////

// chain_to_vector
//   helper: walk a linear cofree<opt, A> (head, then the single opt child, and
// so on) into a std::vector<A> of its head values, root first.  Lets map /
// extend / unfold results be compared by contents.
template<typename _A>
std::vector<_A> chain_to_vector(
    const ::djinterp::DCofree< ::djinterp::testing::opt, _A >& _node
)
{
    std::vector<_A> _out;

    _out.push_back(_node.head());

    ::djinterp::testing::opt<
        std::shared_ptr< ::djinterp::DCofree< ::djinterp::testing::opt, _A > > >
            _layer = _node.unwrap();

    while (_layer.m_has)
    {
        std::shared_ptr< ::djinterp::DCofree< ::djinterp::testing::opt, _A > >
            _child = _layer.m_val;

        _out.push_back(_child->head());
        _layer = _child->unwrap();
    }

    return _out;
}

///////////////////////////////////////////////////////////////////////////////
///                III. NAMED FUNCTORS                                       ///
///////////////////////////////////////////////////////////////////////////////

// - head maps (A -> B) -

// dbl
//   int -> int, double.
struct dbl
{
    int operator()(
        int _x
    ) const
    {
        return (_x * 2);
    }
};

// inc
//   int -> int, add one.
struct inc
{
    int operator()(
        int _x
    ) const
    {
        return (_x + 1);
    }
};

// show
//   int -> std::string (proves cofree_map may change the head type).
struct show
{
    std::string operator()(
        int _x
    ) const
    {
        return std::to_string(_x);
    }
};

// - whole-node maps (cofree<opt,int> -> B), for extend -

// DHeadOfNode
//   cofree<opt,int> -> int: the node's own head (extend with this is identity
// on the head values).
struct DHeadOfNode
{
    int operator()(
        const ::djinterp::DCofree< ::djinterp::testing::opt, int >& _n
    ) const
    {
        return _n.head();
    }
};

// DSuffixSum
//   cofree<opt,int> -> int: the sum of every head in this node's whole
// sub-tree (a genuinely context-dependent co-bind).
struct DSuffixSum
{
    int operator()(
        const ::djinterp::DCofree< ::djinterp::testing::opt, int >& _n
    ) const
    {
        std::vector<int> _v = chain_to_vector(_n);
        int              _s = 0;

        for (std::size_t _i = 0; _i < _v.size(); ++_i)
        {
            _s += _v[_i];
        }

        return _s;
    }
};

// suffix_len
//   cofree<opt,int> -> std::size_t: the number of nodes in this node's
// sub-tree (proves extend may change the head type).
struct suffix_len
{
    std::size_t operator()(
        const ::djinterp::DCofree< ::djinterp::testing::opt, int >& _n
    ) const
    {
        return chain_to_vector(_n).size();
    }
};

// - unfold builders (Seed -> A ; Seed -> F<Seed>) -

// DIdHead
//   int -> int: each node's head is its seed unchanged.
struct DIdHead
{
    int operator()(
        int _s
    ) const
    {
        return _s;
    }
};

// DTimesTen
//   int -> int: each node's head is ten times its seed (proves the head
// builder's value is what lands in the node).
struct DTimesTen
{
    int operator()(
        int _s
    ) const
    {
        return (_s * 10);
    }
};

// descend
//   int -> opt<int>: the child seed is seed-1 while seed > 1, else no child -
// so unfold builds a finite descending chain and terminates.
struct DDescend
{
    opt<int> operator()(
        int _s
    ) const
    {
        return (_s > 1) ? opt<int>(_s - 1) : opt<int>();
    }
};

// - annotated_cata algebras (B, F<Result>) -> Result -
//   Each takes a node's ANNOTATION and its ALREADY-FOLDED children, so the
// child slot carries a Result (an int / size_t / string), never a sub-tree.
// The empty layer is the base case: it contributes the algebra's identity.

// DSumAlg
//   (int, opt<int>) -> int: this head plus the folded suffix's sum.
struct DSumAlg
{
    int operator()(
        int             _ann,
        const opt<int>& _folded
    ) const
    {
        return _ann + (_folded.m_has ? _folded.m_val : 0);
    }
};

// DLenAlg
//   (int, opt<size_t>) -> size_t: one for this node plus the folded suffix's
// length.  Ignores the annotation, which proves the fold is structural.
struct DLenAlg
{
    std::size_t operator()(
        int                     /*_ann*/,
        const opt<std::size_t>& _folded
    ) const
    {
        return static_cast<std::size_t>(1) +
               (_folded.m_has ? _folded.m_val : static_cast<std::size_t>(0));
    }
};

// DMaxAlg
//   (int, opt<int>) -> int: the greater of this head and the folded suffix's
// maximum.
struct DMaxAlg
{
    int operator()(
        int             _ann,
        const opt<int>& _folded
    ) const
    {
        return (_folded.m_has && (_folded.m_val > _ann)) ? _folded.m_val : _ann;
    }
};

// DJoinAlg
//   (int, opt<string>) -> string: this head, comma-joined onto the folded
// suffix (proves the Result type is independent of the annotation type).
struct DJoinAlg
{
    std::string operator()(
        int                     _ann,
        const opt<std::string>& _folded
    ) const
    {
        return std::to_string(_ann) +
               (_folded.m_has ? ("," + _folded.m_val) : std::string());
    }
};

///////////////////////////////////////////////////////////////////////////////
///                IV.  SECTION BLOCK-PROVIDERS  (the runner's surface)      ///
///////////////////////////////////////////////////////////////////////////////

::djinterp::test::DBlockSpec cofree_type_block();
::djinterp::test::DBlockSpec cofree_map_block();
::djinterp::test::DBlockSpec cofree_extend_block();
::djinterp::test::DBlockSpec cofree_unfold_block();
::djinterp::test::DBlockSpec cofree_protocol_block();
::djinterp::test::DBlockSpec cofree_recursion_block();

NS_END  // testing
NS_END  // djinterp

///////////////////////////////////////////////////////////////////////////////
///                V.   opt FUNCTOR REGISTRATION                             ///
///////////////////////////////////////////////////////////////////////////////
//   opt<T> is registered as a Functor (in namespace djinterp, where the primary
// lives) so cofree can map over its F-layer.  map applies the function to the
// engaged value or preserves the empty layer.

NS_DJINTERP

template<typename _Type>
struct functor_traits< ::djinterp::testing::opt<_Type>, void >
{
    using is_specialized = std::true_type;
    using value_type     = _Type;

    template<typename _Function>
    static
    auto map(
        const ::djinterp::testing::opt<_Type>& _fa,
        _Function                              _function
    ) -> ::djinterp::testing::opt< typename std::decay<decltype(_function(_fa.m_val))>::type>
    {
        using mapped_t =
            typename std::decay<decltype(_function(_fa.m_val))>::type;

        return _fa.m_has
            ? ::djinterp::testing::opt<mapped_t>(_function(_fa.m_val))
            : ::djinterp::testing::opt<mapped_t>();
    }
};

NS_END  // djinterp


#endif  // DJINTERP_FUNCTIONAL_COFREE_TESTS_
