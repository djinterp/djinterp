/*******************************************************************************
* djinterp [render]                              render3d_tests_ortho_camera.cpp
*
* Unit tests for render3d::DOrthoCamera: framing, projecting, moving, limits.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/render/cpp/render3d_tests_ortho_camera.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "render3d_tests.hpp"  // corresponding header


namespace djinterp
{
namespace testing
{

namespace
{

using box3 = ::djinterp::math::aabb<3, double>;

// turned
//   a camera on a picture of 800 by 600, turned to two angles.
r3::DOrthoCamera<double>
turned(
    double _yaw,
    double _pitch
)
{
    r3::DOrthoCamera<double> camera;

    camera.m_yaw   = _yaw;
    camera.m_pitch = _pitch;
    camera.set_viewport(r3::viewport<double>(800.0,
                                             600.0));

    return camera;
}

}  // anonymous namespace

/*
tests_ortho_camera_frame
  framing a box fills the view with it and turns nothing
  Tests the following:
  - the target is the box's centre; yaw and pitch are kept
  - of the picture's width and height, the tighter is filled to the margin
  - the depth of every corner lies in the range that is drawn
  - an empty box changes nothing; a point is framed at the centre
*/
bool
tests_ortho_camera_frame()
{
    const r3::viewport<double> vp(800.0,
                                  600.0);
    const box3                 box({ -1.0, 2.0, -3.0 },
                                   { 4.0, 5.0, 1.0 });
    r3::DOrthoCamera<double>   camera = turned(0.6,
                                               0.4);
    double                     low[2]  = { 1e30, 1e30 };
    double                     high[2] = { -1e30, -1e30 };

    camera.frame(box,
                 1.25);

    for (int i = 0; i < 8; ++i)
    {
        const vec3 at = camera.project(corner_of(box,
                                                 i),
                                       vp);

        for (std::size_t j = 0; j < 2; ++j)
        {
            low[j]  = (at[j] < low[j]) ? at[j] : low[j];
            high[j] = (at[j] > high[j]) ? at[j] : high[j];
        }

        // a corner's depth is in the range drawn
        D_TEST_EXPECT(std::fabs(at[2]) < 1.0);
    }

    const double wide  = (high[0] - low[0]) / vp.m_width;
    const double tall  = (high[1] - low[1]) / vp.m_height;
    const double share = (wide > tall) ? wide : tall;

    // the box fills the tighter side to the margin
    D_TEST_EXPECT(near(share,
                       0.8));

    // it is in the middle, across
    D_TEST_EXPECT(near(low[0] + high[0],
                       vp.m_width,
                       1e-6));

    // and down
    D_TEST_EXPECT(near(low[1] + high[1],
                       vp.m_height,
                       1e-6));

    // nothing is turned
    D_TEST_EXPECT(near(camera.m_yaw,
                       0.6));
    D_TEST_EXPECT(near(camera.m_pitch,
                       0.4));

    // nothing to frame
    r3::DOrthoCamera<double> still = camera;

    still.frame(box3::empty());

    // an empty box changes nothing
    D_TEST_EXPECT(near(still.m_height,
                       camera.m_height));
    D_TEST_EXPECT(near_vec(still.m_target,
                           camera.m_target));

    // a single point
    still.frame(box3({ 2.0, 2.0, 2.0 },
                     { 2.0, 2.0, 2.0 }));

    // a point is framed at the centre
    D_TEST_EXPECT(near_vec(still.project(vec3(2.0,
                                              2.0,
                                              2.0),
                                         vp),
                           vec3(400.0,
                                300.0,
                                0.0)));

    return true;
}

/*
tests_ortho_camera_projection
  the camera's ways from the scene to the picture say the same
  Tests the following:
  - project gives what the view and projection matrices give
  - a ray picked at a point's place in the picture goes through the point
  - every ray goes the same way
  - the axes are unit length and square to each other
*/
bool
tests_ortho_camera_projection()
{
    const r3::viewport<double> vp(800.0,
                                  600.0);
    const r3::DOrthoCamera<double> camera = []()
    {
        r3::DOrthoCamera<double> result = turned(-0.7,
                                                 0.9);

        result.m_target = vec3(1.0,
                               -2.0,
                               0.5);
        result.zoom(1.7);
        result.drag(30.0,
                    -12.0,
                    r3::viewport<double>(800.0,
                                         600.0));

        return result;
    }();
    const auto matrix = camera.view_projection();
    const vec3 points[3] = { vec3(0.0,
                                  0.0,
                                  0.0),
                             vec3(1.5,
                                  -2.5,
                                  3.0),
                             vec3(-4.0,
                                  1.0,
                                  0.25) };

    for (const vec3& each : points)
    {
        const vec3 at = camera.project(each,
                                       vp);
        double     clip[3] = { 0.0, 0.0, 0.0 };

        for (std::size_t i = 0; i < 3; ++i)
        {
            const auto row = matrix.row(i);

            clip[i] = row[0] * each[0] +
                      row[1] * each[1] +
                      row[2] * each[2] +
                      row[3];
        }

        const vec3 seen((clip[0] * 0.5 + 0.5) * 800.0,
                        (0.5 - clip[1] * 0.5) * 600.0,
                        clip[2]);

        // project gives what the matrices give
        D_TEST_EXPECT(near_vec(at,
                               seen,
                               1e-9));

        const auto   ray   = camera.pick_ray(at[0],
                                             at[1],
                                             vp);
        const vec3   way   = each - ray.m_origin;
        const double along = la::dot(way,
                                     ray.m_direction);

        // the ray picked there goes through the point
        D_TEST_EXPECT(near_vec(ray.m_origin + ray.m_direction * along,
                               each,
                               1e-9));

        // and the way all rays go
        D_TEST_EXPECT(near_vec(ray.m_direction,
                               camera.forward()));
    }

    // the axes are unit length
    D_TEST_EXPECT(near(la::norm(camera.up()),
                       1.0));
    D_TEST_EXPECT(near(la::norm(camera.right()),
                       1.0));

    // and square to each other
    D_TEST_EXPECT(near_vec(la::cross(camera.right(),
                                     camera.up()),
                           camera.toward()));

    return true;
}

/*
tests_ortho_camera_gestures
  what a hand holds stays under it
  Tests the following:
  - a drag moves a point as far as the hand
  - a pinch, or the wheel, keeps the point between the fingers there
  - a pinch that runs into the closest zoom still keeps it there
  - home takes the moves back
*/
bool
tests_ortho_camera_gestures()
{
    const r3::viewport<double> vp(800.0,
                                  600.0);
    const vec3                 point(0.5,
                                     1.0,
                                     -0.75);
    r3::DOrthoCamera<double>   camera = turned(0.35,
                                               0.25);
    vec3                       before = camera.project(point,
                                                       vp);

    camera.drag(37.0,
                -21.0,
                vp);

    // a drag moves a point as far as the hand
    D_TEST_EXPECT(near_vec(camera.project(point,
                                          vp),
                           before + vec3(37.0,
                                         -21.0,
                                         0.0),
                           1e-9));

    before = camera.project(point,
                            vp);
    camera.pinch(before[0],
                 before[1],
                 before[0] + 5.0,
                 before[1] + 8.0,
                 1.8,
                 vp);

    // a pinch keeps what is between the fingers there
    D_TEST_EXPECT(near_vec(camera.project(point,
                                          vp),
                           before + vec3(5.0,
                                         8.0,
                                         0.0),
                           1e-9));

    // and zooms by the fingers' spread
    D_TEST_EXPECT(near(camera.m_zoom,
                       1.8));

    camera.m_zoom_max = 2.0;
    before            = camera.project(point,
                                       vp);
    camera.pinch(before[0],
                 before[1],
                 before[0],
                 before[1],
                 9.0,
                 vp);

    // the closest zoom stops it
    D_TEST_EXPECT(near(camera.m_zoom,
                       2.0));

    // and the point stays where it was
    D_TEST_EXPECT(near_vec(camera.project(point,
                                          vp),
                           before,
                           1e-9));

    camera.home();

    // home takes the moves back
    D_TEST_EXPECT(near(camera.m_zoom,
                       1.0));
    D_TEST_EXPECT(near_vec(camera.m_shift,
                           vec3(0.0,
                                0.0,
                                0.0)));

    return true;
}

/*
tests_ortho_camera_limits
  the camera's moves stop at their limits
  Tests the following:
  - the pitch and the zoom stay between their least and most
  - hold brings a subject dragged out of the view back, to its share
  - hold leaves a subject that is in view where it is
*/
bool
tests_ortho_camera_limits()
{
    const r3::viewport<double> vp(800.0,
                                  600.0);
    const box3                 box({ -1.0, 0.0, -1.0 },
                                   { 1.0, 3.0, 1.0 });
    r3::DOrthoCamera<double>   camera = turned(0.0,
                                               0.0);

    camera.m_pitch_max = 0.9;
    camera.m_zoom_min  = 0.5;
    camera.orbit(0.2,
                 5.0);
    camera.zoom(0.01);

    // the pitch stops, the yaw goes on
    D_TEST_EXPECT(near(camera.m_pitch,
                       0.9));
    D_TEST_EXPECT(near(camera.m_yaw,
                       0.2));

    // the zoom stops
    D_TEST_EXPECT(near(camera.m_zoom,
                       0.5));

    camera = turned(0.0,
                    0.0);
    camera.frame(box);
    camera.drag(60.0,
                40.0,
                vp);

    const vec3 inside = camera.m_shift;

    camera.hold(box,
                0.6);

    // what is in view stays where it is
    D_TEST_EXPECT(near_vec(camera.m_shift,
                           inside));

    camera.drag(-5000.0,
                0.0,
                vp);
    camera.hold(box,
                0.6);

    // 60 % of the box, 2 wide, is left at the picture's left side
    const vec3 right = camera.project(vec3(1.0,
                                           1.5,
                                           0.0),
                                      vp);
    const vec3 left  = camera.project(vec3(-1.0,
                                           1.5,
                                           0.0),
                                      vp);

    // what was dragged out comes back by its share
    D_TEST_EXPECT(near(right[0] / (right[0] - left[0]),
                       0.6,
                       1e-9));

    return true;
}

}  // namespace testing
}  // namespace djinterp
