/*******************************************************************************
* djinterp [instantiations]                        instantiations_tests_math.cpp
*
*   85 class templates of the math module, each made whole for one set of
* arguments, so that every member of it is compiled, and linked, whether or
* not another suite calls it.
*
*
* requires:  C++20 <--> C++26
* path:      /tests/djinterp/cpp/instantiations/instantiations_tests_math.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "./instantiations_tests.hpp"
// djinterp
#include "../../../../inc/djinterp/modules/math/cpp/calculus/sequence.hpp"
#include "../../../../inc/djinterp/modules/math/cpp/complex.hpp"
#include "../../../../inc/djinterp/modules/math/cpp/constants.hpp"
#include "../../../../inc/djinterp/modules/math/cpp/coordinate/cylindrical.hpp"
#include "../../../../inc/djinterp/modules/math/cpp/coordinate/polar.hpp"
#include "../../../../inc/djinterp/modules/math/cpp/coordinate/spherical.hpp"
#include "../../../../inc/djinterp/modules/math/cpp/expr/program.hpp"
#include "../../../../inc/djinterp/modules/math/cpp/expression.hpp"
#include "../../../../inc/djinterp/modules/math/cpp/function/function.hpp"
#include "../../../../inc/djinterp/modules/math/cpp/functional.hpp"
#include "../../../../inc/djinterp/modules/math/cpp/geometry/edge.hpp"
#include "../../../../inc/djinterp/modules/math/cpp/geometry/geometry_common.hpp"
#include "../../../../inc/djinterp/modules/math/cpp/geometry/named_2d.hpp"
#include "../../../../inc/djinterp/modules/math/cpp/geometry/named_3d.hpp"
#include "../../../../inc/djinterp/modules/math/cpp/geometry/ray.hpp"
#include "../../../../inc/djinterp/modules/math/cpp/geometry/shape_2d.hpp"
#include "../../../../inc/djinterp/modules/math/cpp/geometry/solid.hpp"
#include "../../../../inc/djinterp/modules/math/cpp/geometry/star_2d.hpp"
#include "../../../../inc/djinterp/modules/math/cpp/geometry/star_3d.hpp"
#include "../../../../inc/djinterp/modules/math/cpp/geometry/surface.hpp"
#include "../../../../inc/djinterp/modules/math/cpp/interval/closed_interval.hpp"
#include "../../../../inc/djinterp/modules/math/cpp/interval/discrete_interval.hpp"
#include "../../../../inc/djinterp/modules/math/cpp/interval/interval.hpp"
#include "../../../../inc/djinterp/modules/math/cpp/interval/open_interval.hpp"
#include "../../../../inc/djinterp/modules/math/cpp/linear_algebra/decomposition.hpp"
#include "../../../../inc/djinterp/modules/math/cpp/linear_algebra/dynamic_matrix.hpp"
#include "../../../../inc/djinterp/modules/math/cpp/linear_algebra/eigen.hpp"
#include "../../../../inc/djinterp/modules/math/cpp/linear_algebra/matrix.hpp"
#include "../../../../inc/djinterp/modules/math/cpp/linear_algebra/svd.hpp"
#include "../../../../inc/djinterp/modules/math/cpp/quaternion.hpp"


// djinterp/modules/math/cpp/calculus/sequence.hpp
template struct djinterp::math::arithmetic_sequence<>;
template struct djinterp::math::geometric_sequence<>;
template struct djinterp::math::power_sequence<>;
template struct djinterp::math::sequence<std::function<int(int)>>;

// djinterp/modules/math/cpp/complex.hpp
template class djinterp::math::complex<double>;
template class djinterp::math::complex<float>;
template class djinterp::math::complex<long double>;

// djinterp/modules/math/cpp/constants.hpp
template struct djinterp::math::constants::of<>;
template struct djinterp::math::number_base<int, 4>;
template struct djinterp::math::rational<4>;

// djinterp/modules/math/cpp/coordinate/cylindrical.hpp
template struct djinterp::math::cylindrical<>;

// djinterp/modules/math/cpp/coordinate/polar.hpp
template struct djinterp::math::polar<>;

// djinterp/modules/math/cpp/coordinate/spherical.hpp
template struct djinterp::math::spherical<>;

// djinterp/modules/math/cpp/expr/program.hpp
template class djinterp::math::expr_program<double>;
template class djinterp::math::expr_program<float>;

// djinterp/modules/math/cpp/expression.hpp
template struct djinterp::math::constant_node<int>;

// djinterp/modules/math/cpp/function/function.hpp
template struct djinterp::math::function_builder<int>;
template struct djinterp::math::function_of<int, 4>;
template struct djinterp::math::math_function<std::string, std::string, 4>;
template struct djinterp::math::parametric_node<4, int>;

// djinterp/modules/math/cpp/functional.hpp
template class djinterp::math::functional::predicate_adapter<
    std::function<int(int)>>;
template class djinterp::math::functional::unary_adapter<
    std::function<int(int)>>;

// djinterp/modules/math/cpp/geometry/edge.hpp
template struct djinterp::math::line_segment<djinterp::math::cartesian<2>>;
template struct djinterp::math::line_segment<djinterp::math::cartesian<3>>;
template struct djinterp::math::quadratic_bezier<djinterp::math::cartesian<2>>;
template struct djinterp::math::quadratic_bezier<djinterp::math::cartesian<3>>;
template struct djinterp::math::cubic_bezier<djinterp::math::cartesian<2>>;
template struct djinterp::math::cubic_bezier<djinterp::math::cartesian<3>>;
template struct djinterp::math::arc<djinterp::math::cartesian<2>>;
template struct djinterp::math::polyline_edge<djinterp::math::cartesian<2>, 4>;
template struct djinterp::math::polyline_edge<djinterp::math::cartesian<3>, 4>;

// djinterp/modules/math/cpp/geometry/geometry_common.hpp
template struct djinterp::math::aabb<4>;

// djinterp/modules/math/cpp/geometry/named_2d.hpp
template struct djinterp::math::annulus<>;
template struct djinterp::math::circle<>;
template struct djinterp::math::circular_sector<>;
template struct djinterp::math::circular_segment<>;
template struct djinterp::math::ellipse<>;
template struct djinterp::math::rectangle<>;
template struct djinterp::math::regular_polygon<>;
template struct djinterp::math::square<>;
template struct djinterp::math::triangle<>;

// djinterp/modules/math/cpp/geometry/named_3d.hpp
template struct djinterp::math::box<>;
template struct djinterp::math::cone<>;
template struct djinterp::math::cube<>;
template struct djinterp::math::cylinder<>;
template struct djinterp::math::ellipsoid<>;
template struct djinterp::math::frustum<>;
template struct djinterp::math::hemisphere<>;
template struct djinterp::math::regular_prism<>;
template struct djinterp::math::regular_pyramid<>;
template struct djinterp::math::sphere<>;
template struct djinterp::math::spherical_cap<>;
template struct djinterp::math::torus<>;

// djinterp/modules/math/cpp/geometry/ray.hpp
template struct djinterp::math::ray<>;

// djinterp/modules/math/cpp/geometry/shape_2d.hpp
template struct djinterp::math::polygon<djinterp::math::cartesian<2>, 4>;

// djinterp/modules/math/cpp/geometry/solid.hpp
template class djinterp::math::triangle_mesh<
    djinterp::math::cartesian<3>,
    4,
    4>;

// djinterp/modules/math/cpp/geometry/star_2d.hpp
template struct djinterp::math::hexagonal_star<>;
template struct djinterp::math::n_pointed_star<>;
template struct djinterp::math::star_polygon<>;

// djinterp/modules/math/cpp/geometry/star_3d.hpp
template struct djinterp::math::great_dodecahedron<>;
template struct djinterp::math::great_icosahedron<>;
template struct djinterp::math::great_stellated_dodecahedron<>;
template struct djinterp::math::small_stellated_dodecahedron<>;
template struct djinterp::math::stella_octangula<>;

// djinterp/modules/math/cpp/geometry/surface.hpp
template struct djinterp::math::bilinear_patch<>;
template struct djinterp::math::triangle_surface<>;
template class djinterp::math::planar_polygon_surface<
    djinterp::math::cartesian<3>,
    4>;

// djinterp/modules/math/cpp/interval/closed_interval.hpp
template struct djinterp::math::closed_interval<int, 4, 4>;

// djinterp/modules/math/cpp/interval/discrete_interval.hpp
template struct djinterp::math::discrete_interval<int, 4, 4>;

// djinterp/modules/math/cpp/interval/interval.hpp
template struct djinterp::math::interval<int, 4, 4>;

// djinterp/modules/math/cpp/interval/open_interval.hpp
template struct djinterp::math::runtime_open_interval<int>;
template struct djinterp::math::open_interval<int, 1, 9>;

// djinterp/modules/math/cpp/linear_algebra/decomposition.hpp
template class djinterp::math::linalg::lu_decomposition<double, 3>;
template class djinterp::math::linalg::qr_decomposition<double, 4, 3>;
template class djinterp::math::linalg::cholesky_decomposition<double, 3>;
template class djinterp::math::linalg::lu_decomposition<float, 4>;

// djinterp/modules/math/cpp/linear_algebra/dynamic_matrix.hpp
template class djinterp::math::linalg::dynamic_matrix<int>;

// djinterp/modules/math/cpp/linear_algebra/eigen.hpp
template class djinterp::math::linalg::eigenpair<int, 4>;
template class djinterp::math::linalg::eigenvalue_set<int, 4>;
template class djinterp::math::linalg::symmetric_eigen<double, 3>;
template class djinterp::math::linalg::general_eigen<double, 3>;

// djinterp/modules/math/cpp/linear_algebra/matrix.hpp
template class djinterp::math::linalg::matrix<int, 4, 4>;
template class djinterp::math::linalg::matrix<double, 3, 3>;

// djinterp/modules/math/cpp/linear_algebra/svd.hpp
template class djinterp::math::linalg::svd_decomposition<double, 4, 3>;

// djinterp/modules/math/cpp/quaternion.hpp
template struct djinterp::math::quaternion<>;
