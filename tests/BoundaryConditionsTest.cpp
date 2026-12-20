//
// Created by hutj on 02.12.26.
//

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <set>
#include <vector>

#include "SimulationParameters.h"
#include "TestHelpers.h"
#include "forces/LennardJones.h"
#include "utils/ArrayUtils.h"

using testHelpers::CallCountingForce;
using testHelpers::InspectableLinkedCellsContainer;
using testHelpers::makeParticles;

namespace {
constexpr std::array<std::array<BoundaryCondition, 2>, 3> outflow{
    {{OUTFLOW, OUTFLOW}, {OUTFLOW, OUTFLOW}, {OUTFLOW, OUTFLOW}}};
constexpr std::array<std::array<BoundaryCondition, 2>, 3> reflecting{
    {{REFLECTING, REFLECTING}, {REFLECTING, REFLECTING}, {REFLECTING, REFLECTING}}};
constexpr std::array<std::array<BoundaryCondition, 2>, 3> periodic{
    {{PERIODIC, PERIODIC}, {PERIODIC, PERIODIC}, {PERIODIC, PERIODIC}}};

// force on a particle that is 0.5 from a reflective boundary (when using the sigma = 1 and epsilon = 5)
constexpr double reflective_force = 120.0;

// dummy field because we dont want gravity changing the forces
const forces::GravityField no_field(0);

// helper to compute the force expected force between particles at positions x1 and x2
std::array<double, 3> ljForce(const std::array<double, 3> &x1, const std::array<double, 3> &x2) {
    const auto particles = makeParticles({x1, x2});
    return forces::LennardJones(3).calculateForce(particles.getConstHandle(0), particles.getConstHandle(1));
}
}  // namespace

// Tests that if there are particles in the Halo they all get deleted and cells in inner cells dont get touched.
// We tests this by creating a cuboid that intersects with the domain boundary that way we catch particles that exist
// only in one halo but also in two and 3 halos.
TEST(OutflowTest, deletionOfParticlesInHalo) {
    // every axis goes from 0 to 6 with a cutoff size 3 so two inner cells
    // the halo then goes from -3 to 0 and from 6 to 9 so one more cell around the domain
    InspectableLinkedCellsContainer container({0, 0, 0}, {6, 6, 6}, outflow, true, 3.0);

    // Building a cuboid from -4 to 9 on every axis lets us test a particles in every possible cell and beyond the halo.
    // We then expect the outflow to cut this down to the 0 to 6 cube again.
    // Every particle gets its own type so we can tell them apart later.
    std::set<int> particles_inside;
    int type = 0;
    for (int x = -4; x <= 9; ++x) {
        for (int y = -4; y <= 9; ++y) {
            for (int z = -4; z <= 9; ++z) {
                if (x >= 0 && x < 6 && y >= 0 && y < 6 && z >= 0 && z < 6) {
                    particles_inside.insert(type);
                }
                container.emplaceBack({1.0 * x, 1.0 * y, 1.0 * z}, {0.0, 0.0, 0.0}, 1.0, type);
                type++;
            }
        }
    }
    ASSERT_EQ(particles_inside.size(), 6 * 6 * 6);

    // a force that does nothing, so only the boundary conditions change the container
    const CallCountingForce force;
    container.updateForce(force, no_field);

    std::set<int> particles_remaining;
    for (std::size_t i = 0; i < container.size(); ++i) {
        particles_remaining.insert(container.getConstHandle(i).getType());
    }

    // check that exactly those particles in the 0 to 6 cube remain
    EXPECT_EQ(container.size(), particles_inside.size());
    EXPECT_EQ(particles_remaining, particles_inside);
}

// Tests that the boundary condition application happens before any force update so there are never cells in the halo
// that could act on forces in the inner cells. We had this bug before, because the forward stencil captures cells in
// the halo as well so if they already have to be empty at that point.
TEST(OutflowTest, deletionBeforeForceUpdate) {
    // the upper halo only because the forward stencil problem only happens there.
    InspectableLinkedCellsContainer container({0, 0, 0}, {6, 6, 1}, outflow, false, 3.0);

    // one particle in the domain one in the halo
    container.emplaceBack({5.5, 3.0, 0.0}, {0.0, 0.0, 0.0}, 1.0, 0);
    container.emplaceBack({6.5, 3.0, 0.0}, {0.0, 0.0, 0.0}, 1.0, 1);

    const CallCountingForce force;
    container.updateForce(force, no_field);

    // check that the halo particle is gone and didn't act on the inner one
    // if the halo is gone there is no pair of particles and so no force computation
    ASSERT_EQ(container.size(), 1);
    EXPECT_EQ(container.getConstHandle(0).getType(), 0);
    EXPECT_EQ(force.function_calls, 0);
}

// Test that a particle is reflected close to the boundary for reflective boundary conditions
// We create multiple particles along one boundary and then call updateForce. The test then checks that all
// particles are repelled at a right angle from the boundary. This ensures the reflection works and that the ghost
// particle only has an effect on the single particle not on surrounding ones as well.
TEST(ReflectiveBoundariesTest, reflectionFromGhostParticle) {
    InspectableLinkedCellsContainer container({0, 0, 0}, {20, 9, 1}, reflecting, false, 3.0);
    const forces::LennardJones force(3);

    // a line of particles along the lower y boundary
    for (int i = 0; i < 5; ++i) {
        container.emplaceBack({3.5 * (i + 1), 0.5, 0.0}, {0.0, 0.0, 0.0}, 1.0, i, 1, 5);
    }

    container.updateForce(force, no_field);

    // check the ghost particles are gone
    ASSERT_EQ(container.size(), 5);
    // check the force direction and size
    for (std::size_t i = 0; i < container.size(); ++i) {
        const auto f = container.getConstHandle(i).getF();
        EXPECT_EQ(f[0], 0.0);
        EXPECT_DOUBLE_EQ(f[1], reflective_force);
        EXPECT_EQ(f[2], 0.0);
    }
}

// Test that a particle is not attracted to the boundary (or to the ghost particle). Creating a line of particles along
// a reflective boundary in a distance of more than 1/2*2^(1/6) sigma means when calling updateForce they
// should not have any force at all. The boundary shouldn't repel here and should never attract and
// the particles are too far apart to act on each other.
TEST(ReflectiveBoundariesTest, noAttractionToGhostParticle) {
    InspectableLinkedCellsContainer container({0, 0, 0}, {20, 9, 1}, reflecting, false, 3.0);
    const forces::LennardJones force(3);

    // a line of particles along the lower y boundary (in the cutoff but not in the repulsive range of LJ)
    for (int i = 0; i < 5; ++i) {
        container.emplaceBack({3.5 * (i + 1), 1.0, 0.0}, {0.0, 0.0, 0.0}, 1.0, i, 1, 5);
    }

    container.updateForce(force, no_field);

    // check the ghost particles are gone
    ASSERT_EQ(container.size(), 5);
    // check no force was applied
    for (std::size_t i = 0; i < container.size(); ++i) {
        EXPECT_EQ(container.getConstHandle(i).getF(), (std::array{0.0, 0.0, 0.0}));
    }
}

// Test that a particle is reflected from multiple directions in a corner. We place a particle  at equal distance from
// the boundaries in a corner of the domain and make sure the repulsive force points directly to the center of the
// domain.
TEST(ReflectiveBoundariesTest, reflectionFromMultipleDirections) {
    InspectableLinkedCellsContainer container({0, 0, 0}, {9, 9, 9}, reflecting, true, 3.0);
    const forces::LennardJones force(3);

    // lower domain corner
    container.emplaceBack({0.5, 0.5, 0.5}, {0.0, 0.0, 0.0}, 1.0, 0, 1, 5);

    container.updateForce(force, no_field);

    // each boundary should push with the same force
    const auto f = container.getConstHandle(0).getF();
    EXPECT_DOUBLE_EQ(f[0], reflective_force);
    EXPECT_DOUBLE_EQ(f[1], reflective_force);
    EXPECT_DOUBLE_EQ(f[2], reflective_force);
}

// Check that periodic cells contains the cells that border a periodic boundary exactly once and nothing else.
// Test this both in 2D and 3D and also make sure that we can have a different boundary condition that does then not end
// up in the periodic cells.
TEST(PeriodicBoundariesTest, periodicCells) {
    // 4 x 3
    constexpr std::array<std::array<BoundaryCondition, 2>, 3> periodic_x{
        {{PERIODIC, PERIODIC}, {OUTFLOW, OUTFLOW}, {OUTFLOW, OUTFLOW}}};
    const InspectableLinkedCellsContainer container_2d({0, 0, 0}, {12, 9, 1}, periodic_x, false, 3.0);

    // periodic cells are those that have x = 0 or x = 3
    EXPECT_EQ(container_2d.periodic_cells, (std::vector<std::size_t>{7, 10, 13, 16, 19, 22}));

    // 3 x 3 x 3
    const InspectableLinkedCellsContainer container_3d({0, 0, 0}, {9, 9, 9}, periodic, true, 3.0);

    // has to contain everything except the center cell
    std::vector<std::size_t> expected;
    for (const std::size_t cell : container_3d.inner_cells) {
        if (cell != container_3d.cellPositionToIndex({1, 1, 1})) {
            expected.push_back(cell);
        }
    }
    ASSERT_EQ(expected.size(), 26);
    EXPECT_EQ(container_3d.periodic_cells, expected);
}

// Test that a particle in the halo gets moved to the opposing boundary. Test this for a particle sitting in a simple
// halo an edge of a 3d domain (so two separate halos) and a corner (so in 3 separate halos).
// Also ensure that there are no more ghost particles afterwards.
TEST(PeriodicBoundariesTest, moveParticlesFromHalo) {
    InspectableLinkedCellsContainer container({0, 0, 0}, {9, 9, 9}, periodic, true, 3.0);

    // simple halo (lower x), edge halo (upper x, lower y) and corner halo (lower x, upper y, lower z)
    container.emplaceBack({-0.5, 4.5, 4.5}, {0.0, 0.0, 0.0}, 1.0, 0);
    container.emplaceBack({9.5, -0.5, 4.5}, {0.0, 0.0, 0.0}, 1.0, 1);
    container.emplaceBack({-0.5, 9.5, -0.5}, {0.0, 0.0, 0.0}, 1.0, 2);

    // force does nothing so any change is from the boundary condition
    const CallCountingForce force;
    container.updateForce(force, no_field);

    // make sure the ghost particles are gone again
    ASSERT_EQ(container.size(), 3);

    // make sure all the particles now sit inside the domain at the right position
    EXPECT_EQ(container.getConstHandle(0).getX(), (std::array{8.5, 4.5, 4.5}));
    EXPECT_EQ(container.getConstHandle(1).getX(), (std::array{0.5, 8.5, 4.5}));
    EXPECT_EQ(container.getConstHandle(2).getX(), (std::array{8.5, 0.5, 8.5}));
}

// Test interactions across the periodic domain by inserting particles that can only interact across the periodic
// boundary, running an update force and checking that they are attracted to each other.
// Check this for particle pairs in normal boundary cells, cells that are in 2 and in 3 boundaries.
// Also ensure that there are no more ghost particles afterwards.
TEST(PeriodicBoundariesTest, interactionAcrossBoundary) {
    // pairs of particles that are further than r_cutoff from each other
    // across the periodic boundaries they sit at 1.5 so they should attract
    std::vector<std::array<double, 3>> lower = {{0.75, 4.5, 4.5}, {0.75, 0.75, 4.5}, {0.75, 0.75, 0.75}};
    std::vector<std::array<double, 3>> upper = {{8.25, 4.5, 4.5}, {8.25, 8.25, 4.5}, {8.25, 8.25, 8.25}};

    // the position of the ghost particles that interact with the upper particle partner (for computing the expected
    // forces)
    std::vector<std::array<double, 3>> shifted_upper = {{-0.75, 4.5, 4.5}, {-0.75, -0.75, 4.5}, {-0.75, -0.75, -0.75}};

    const forces::LennardJones force(3);

    // we check one pair at a time
    for (std::size_t i = 0; i < lower.size(); ++i) {
        InspectableLinkedCellsContainer container({0, 0, 0}, {9, 9, 9}, periodic, true, 3.0);

        container.emplaceBack(lower[i], {0.0, 0.0, 0.0}, 1.0, 0, 1, 5);
        container.emplaceBack(upper[i], {0.0, 0.0, 0.0}, 1.0, 1, 1, 5);

        container.updateForce(force, no_field);

        // check the ghost particles are gone
        ASSERT_EQ(container.size(), 2);

        // check that the partilces feel the right forces
        const auto f_lower = container.getConstHandle(0).getF();
        const auto f_upper = container.getConstHandle(1).getF();

        const auto expected_force = ljForce(lower[i], shifted_upper[i]);
        EXPECT_EQ(f_lower, expected_force);
        EXPECT_EQ(f_upper, -1.0 * expected_force);
    }
}

// Test that a cell in a halo corner that would be deleted by outflow is actually deleted and not moved to the boundary
// by the periodic boundary condition.
TEST(PeriodicBoundariesTest, outflowCornerIsDeleted) {
    constexpr std::array<std::array<BoundaryCondition, 2>, 3> periodic_x{
        {{PERIODIC, PERIODIC}, {OUTFLOW, OUTFLOW}, {OUTFLOW, OUTFLOW}}};
    InspectableLinkedCellsContainer container({0, 0, 0}, {9, 9, 1}, periodic_x, false, 3.0);

    // particles in all four corners that should get deleted because they sit in an outflow boundary
    container.emplaceBack({-0.5, -0.5, 0.0}, {0.0, 0.0, 0.0}, 1.0, 0);
    container.emplaceBack({9.5, -0.5, 0.0}, {0.0, 0.0, 0.0}, 1.0, 1);
    container.emplaceBack({-0.5, 9.5, 0.0}, {0.0, 0.0, 0.0}, 1.0, 2);
    container.emplaceBack({9.5, 9.5, 0.0}, {0.0, 0.0, 0.0}, 1.0, 3);

    const CallCountingForce force;
    container.updateForce(force, no_field);

    ASSERT_EQ(container.size(), 0);
}

// Test that a halo corner with both a periodic and an outflow / reflective boundary does not interact with the opposing
// corner but does interact with the opposite side on the periodic axis.
TEST(PeriodicBoundariesTest, cornerWithNonPeriodicBoundary) {
    const forces::LennardJones force(3);

    constexpr std::array<std::array<BoundaryCondition, 2>, 3> conditions{
        {{PERIODIC, PERIODIC}, {REFLECTING, REFLECTING}, {OUTFLOW, OUTFLOW}}};
    InspectableLinkedCellsContainer container({0, 0, 0}, {9, 9, 1}, conditions, false, 3.0);

    // particle in a corner, particle on the opposite side of the periodic boundary and particle in the opposing corner
    // -> only the opposing side particle should feel any force
    container.emplaceBack({0.75, 0.75, 0.0}, {0.0, 0.0, 0.0}, 1.0, 0, 1, 5);
    container.emplaceBack({8.25, 0.75, 0.0}, {0.0, 0.0, 0.0}, 1.0, 1, 1, 5);
    container.emplaceBack({8.25, 8.25, 0.0}, {0.0, 0.0, 0.0}, 1.0, 2, 1, 5);

    container.updateForce(force, no_field);

    ASSERT_EQ(container.size(), 3);

    // the corner particle only feels the opposite side particle shifted across the x boundary
    const auto expected_force = ljForce({0.75, 0.75, 0.0}, {-0.75, 0.75, 0.0});
    EXPECT_EQ(container.getConstHandle(0).getF(), expected_force);
    EXPECT_EQ(container.getConstHandle(1).getF(), -1.0 * expected_force);

    // the opposing corner does not feel any force as the ghost particle would sit behind the reflective boundary which
    // is not allowed.
    EXPECT_EQ(container.getConstHandle(2).getF(), (std::array{0.0, 0.0, 0.0}));
}
