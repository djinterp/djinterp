/*******************************************************************************
* djinterp [render]                                      render3d_tests_pose.cpp
*
* Unit tests for render3d's poses: joints, skins and shape keys.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/modules/render/cpp/render3d_tests_pose.cpp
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

// arm
//   three joints a unit apart along y, the last listed first, the middle one
// bent a quarter turn about z.
std::vector<r3::DJoint<double> >
arm()
{
    std::vector<r3::DJoint<double> > joints(3);
    const double                     half = std::sqrt(0.5);

    joints[0].m_parent      = 2;
    joints[0].m_translation = vec3(0.0,
                                   1.0,
                                   0.0);
    joints[1].m_translation = vec3(0.0,
                                   1.0,
                                   0.0);
    joints[2].m_parent      = 1;
    joints[2].m_translation = vec3(0.0,
                                   1.0,
                                   0.0);
    joints[2].m_rotation    = { { 0.0, 0.0, half, half } };

    return joints;
}

// origin
//   where a matrix puts the origin.
vec3
origin(
    const matrix4& _matrix
)
{
    return vec3(_matrix(0,
                        3),
                _matrix(1,
                        3),
                _matrix(2,
                        3));
}

}  // anonymous namespace

/*
tests_pose_joints
  joints' matrices, whatever order the joints come in
  Tests the following:
  - each joint stands on its parent, a parent listed after it too
  - a joint's scale and turn carry its children
  - a parent that is not there is none; a ring of joints comes to an end
*/
bool
tests_pose_joints()
{
    auto joints   = arm();
    auto matrices = r3::joint_matrices(joints);

    // the first and the second straight up, the last to the side
    D_TEST_REQUIRE(matrices.size() == 3u);
    D_TEST_EXPECT(near_vec(origin(matrices[1]),
                           vec3(0.0,
                                1.0,
                                0.0)));
    D_TEST_EXPECT(near_vec(origin(matrices[2]),
                           vec3(0.0,
                                2.0,
                                0.0)));
    D_TEST_EXPECT(near_vec(origin(matrices[0]),
                           vec3(-1.0,
                                2.0,
                                0.0)));

    // twice as large from the first on
    joints[1].m_scale = vec3(2.0,
                             2.0,
                             2.0);
    matrices          = r3::joint_matrices(joints);

    D_TEST_EXPECT(near_vec(origin(matrices[0]),
                           vec3(-2.0,
                                3.0,
                                0.0)));

    // no such parent
    joints[1].m_parent = 17;
    matrices           = r3::joint_matrices(joints);

    D_TEST_EXPECT(near_vec(origin(matrices[1]),
                           vec3(0.0,
                                1.0,
                                0.0)));

    // each other's parent, and its own
    joints[1].m_parent = 0;

    D_TEST_EXPECT(r3::joint_matrices(joints).size() == 3u);

    joints[1].m_parent = 1;
    matrices           = r3::joint_matrices(joints);

    D_TEST_EXPECT(near_vec(origin(matrices[1]),
                           vec3(0.0,
                                1.0,
                                0.0)));

    return true;
}

/*
tests_pose_skin
  a drawable in a pose
  Tests the following:
  - in the pose it was bound in, nothing moves
  - a vertex goes with its joint, one of two joints half with each
  - its normal turns with it and stays unit length
  - shape keys move vertices before the joints do, by their weight
  - without a skin only the shape keys count
*/
bool
tests_pose_skin()
{
    const drawable                   rest = r3::make_drawable(floor_mesh(1.0));
    std::vector<r3::DJoint<double> > joints(2);
    std::vector<matrix4>             unbinds(2,
                                             matrix4::identity());
    std::vector<r3::DShapeKey>       keys(1);
    r3::DSkin                        skin;
    const double                     half = std::sqrt(0.5);

    // corner 0 with the first joint, 1 with the second, 2 with both
    skin.m_joints  = { 0u, 0u, 0u, 0u,
                       1u, 0u, 0u, 0u,
                       0u, 1u, 0u, 0u,
                       0u, 0u, 0u, 0u };
    skin.m_weights = { 1.0f, 0.0f, 0.0f, 0.0f,
                       1.0f, 0.0f, 0.0f, 0.0f,
                       0.5f, 0.5f, 0.0f, 0.0f,
                       1.0f, 0.0f, 0.0f, 0.0f };

    // a key that lifts corner 1
    keys[0].m_offsets.assign(12,
                             0.0f);
    keys[0].m_offsets[4] = 2.0f;

    auto shown = r3::posed(rest,
                           keys,
                           skin,
                           r3::skin_matrices(joints,
                                             unbinds));

    // nothing has moved
    D_TEST_EXPECT(shown.m_positions == rest.m_positions);
    D_TEST_EXPECT(shown.m_normals == rest.m_normals);

    // the second joint a quarter turn about z, and three to the right
    joints[1].m_rotation    = { { 0.0, 0.0, half, half } };
    joints[1].m_translation = vec3(3.0,
                                   0.0,
                                   0.0);
    keys[0].m_weight        = 0.5f;
    shown                   = r3::posed(rest,
                                        keys,
                                        skin,
                                        r3::skin_matrices(joints,
                                                          unbinds));

    // corner 1, at (1, 0, -1) and lifted by 1, turned to (-1, 1) and moved
    D_TEST_EXPECT(near_vec(r3::vertex_of<double>(shown.m_positions,
                                                 0),
                           vec3(-1.0,
                                0.0,
                                -1.0),
                           1e-6));
    D_TEST_EXPECT(near_vec(r3::vertex_of<double>(shown.m_positions,
                                                 1),
                           vec3(2.0,
                                1.0,
                                -1.0),
                           1e-6));
    D_TEST_EXPECT(near_vec(r3::vertex_of<double>(shown.m_normals,
                                                 1),
                           vec3(-1.0,
                                0.0,
                                0.0),
                           1e-6));

    // corner 2, at (1, 0, 1): half with each
    D_TEST_EXPECT(near_vec(r3::vertex_of<double>(shown.m_positions,
                                                 2),
                           vec3(2.0,
                                0.5,
                                1.0),
                           1e-6));
    D_TEST_EXPECT(near(la::norm(r3::vertex_of<double>(shown.m_normals,
                                                      2)),
                       1.0,
                       1e-6));

    // no skin
    shown = r3::posed(rest,
                      keys,
                      r3::DSkin(),
                      r3::skin_matrices(joints,
                                        unbinds));

    D_TEST_EXPECT(near_vec(r3::vertex_of<double>(shown.m_positions,
                                                 1),
                           vec3(1.0,
                                1.0,
                                -1.0),
                           1e-6));

    return true;
}

}  // namespace testing
}  // namespace djinterp
