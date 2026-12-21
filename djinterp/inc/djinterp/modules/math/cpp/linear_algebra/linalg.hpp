/*******************************************************************************
* djinterp [math]                                                     linalg.hpp
*
* Umbrella header for the linear-algebra subframework.
*   Includes every public linalg header. Users may also include the sub-headers
* directly when they want to keep compile times tight or depend only on a slice
* of the framework.
*
* DIRECTORY MAP (built):
*   linalg_common.hpp - nested namespace, vector/matrix forward decls,
*                       structural traits (is_vector / is_matrix /
*                       is_square_matrix), the constexpr scalar kernel
*                       (sqrt / abs / acos), and the default tolerance
*   vector.hpp        - fixed-size vector<Type, N>: arithmetic, dot, cross,
*                       norms, normalize, projection/rejection, angle, lerp,
*                       map/reduce, and the procedural free-function spellings
*   matrix.hpp        - fixed-size matrix<Type, Rows, Cols>: arithmetic,
*                       matrix*matrix and matrix*vector products, transpose,
*                       trace, Frobenius norm, integer powers, the linear-map
*                       operator() bridge, and the procedural spellings
*   square.hpp        - square-matrix operations: determinant (fraction-free),
*                       inverse (Gauss-Jordan), invertibility tests, submatrix /
*                       minor / cofactor / cofactor_matrix, adjugate,
*                       orthogonality test
*   decomposition.hpp - matrix factorizations as factor-once objects: LU
*                       (partial pivot, P A = L U), QR (Householder, A = Q R),
*                       Cholesky (A = L L^T); factories lu / qr / cholesky
*   solve.hpp         - linear-system solvers: solve (square, LU), triangular
*                       forward/back substitution, solve_spd (Cholesky),
*                       least_squares (overdetermined, QR)
*   eigen.hpp         - eigenproblems: symmetric Jacobi (values + orthonormal
*                       vectors), power iteration (dominant pair), shifted QR
*                       algorithm (real eigenvalues), general eigenvectors via
*                       inverse iteration; eigen_symmetric / power_iteration /
*                       eigenvalues_qr / eigen_general
*   transform.hpp     - transformation builders (scaling, rotation,
* translation),
*                       homogeneous coordinates (to/from, transform_point /
*                       transform_direction), and the std::array geometry bridge
*                       (to_array / to_vector)
*   svd.hpp           - singular value decomposition (one-sided Jacobi) and the
*                       Moore-Penrose pseudoinverse; svd / pseudoinverse / pinv
*   dynamic_matrix.hpp - runtime-sized, heap-backed matrix companion (NOT
*                       constexpr) mirroring the fixed-size API, with a
*                       from_fixed / to_fixed bridge to matrix<Type, Rows, Cols>
*   lazy.hpp          - the opt-in lazy type, from C++11 (empty below it):
*                       lazy(x) and its operators build an expression of
*                       vectors and matrices, eval and assign compute it
*                       each element once, the eager bits (step 34)
*
* NAMESPACE:
*   All types and functions live in djinterp::math::linalg (one level deeper
* than the geometry subframework - see linalg_common.hpp for the rationale).
*
* WIRING INTO math.hpp:
*   add  #include "./linalg/linalg.hpp"  alongside the geometry/calculus
* includes in /inc/math/math.hpp to pull the subframework into the math
* umbrella.
*
* HOW TO USE
* ----------
*   Include it, or math.hpp, for the whole linear-algebra subframework, in
* djinterp::math::linalg; or include one of its headers alone.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It compiles at every level from C++98;
* lazy.hpp is from C++11, empty below. Each header it includes keeps its own
* level and knobs, as its banner says.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/linear_algebra/linalg.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.22
*                                                            revised: 2026.12.15
*******************************************************************************/

#ifndef DJINTERP_MATH_LINEAR_ALGEBRA_LINALG_HPP
#define DJINTERP_MATH_LINEAR_ALGEBRA_LINALG_HPP 1

// djinterp
#include "./linalg_common.hpp"
// core value types
#include "./vector.hpp"
#include "./matrix.hpp"
// operations
#include "./square.hpp"
#include "./decomposition.hpp"
#include "./solve.hpp"
#include "./eigen.hpp"
#include "./svd.hpp"
// transforms
#include "./transform.hpp"
// runtime-sized companion
#include "./dynamic_matrix.hpp"
// the opt-in lazy type (C++11)
#include "./lazy.hpp"


#endif  // DJINTERP_MATH_LINEAR_ALGEBRA_LINALG_HPP
