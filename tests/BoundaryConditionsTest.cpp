//
// Created by hutj on 02.12.26.
//

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <set>

#include "SimulationParameters.h"
#include "TestHelpers.h"
#include "forces/LennardJones.h"

using testHelpers::CallCountingForce;
using testHelpers::InspectableLinkedCellsContainer;

namespace {
constexpr std::array<std::array<BoundaryCondition, 2>, 3> outflow{
    {{OUTFLOW, OUTFLOW}, {OUTFLOW, OUTFLOW}, {OUTFLOW, OUTFLOW}}};
constexpr std::array<std::array<BoundaryCondition, 2>, 3> reflecting{
    {{REFLECTING, REFLECTING}, {REFLECTING, REFLECTING}, {REFLECTING, REFLECTING}}};

// force on a particle that is 0.5 from a reflective boundary (when using the sigma = 1 and epsilon = 5)
constexpr double reflective_force = 120.0;
}  // namespace

// Tests that if there are particles in the Halo they all get deleted and cells in inner cells dont get touched.
// We tests this by creating a cuboid that intersects with the domain boundary that way we catch particles that exist
// only in one halo but also in two and 3 halos.
TEST(OutflowTest, deletionOfParticlesInHalo) {
    // every axis goes from 0 to 6 with a cutoff size 3 so two inner cells
    // the halo then goes from -3 to 0 and from 6 to 9 so one more cell around the domain
    InspectableLinkedCellsContainer container({0, 0, 0}, {6, 6, 6}, outflow, true, 3.0, 1.0);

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

    container.applyBoundaryConditions(*std::make_unique<forces::LennardJones>(1, 5, 3));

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
    InspectableLinkedCellsContainer container({0, 0, 0}, {6, 6, 1}, outflow, false, 3.0, 1.0);

    // one particle in the domain one in the halo
    container.emplaceBack({5.5, 3.0, 0.0}, {0.0, 0.0, 0.0}, 1.0, 0);
    container.emplaceBack({6.5, 3.0, 0.0}, {0.0, 0.0, 0.0}, 1.0, 1);

    const CallCountingForce force;
    const std::unique_ptr<forces::GravityField> field = std::make_unique<forces::GravityField>(0);
    container.updateForce(force, *field);

    // check that the halo particle is gone and didn't act on the inner one
    // if the halo is gone there is no pair of particles and so no force computation
    ASSERT_EQ(container.size(), 1);
    EXPECT_EQ(container.getConstHandle(0).getType(), 0);
    EXPECT_EQ(force.function_calls, 0);
}

// Test that a particle is reflected close to the boundary for reflective boundary conditions
// We create multiple particles along one boundary and then call applyBoundaryCondition. The test then checks that all
// particles are repelled at a right angle from the boundary. This ensures the reflection works and that the ghost
// particle only has an effect on the single particle not on surrounding ones as well.
TEST(ReflectiveBoundariesTest, reflectionFromGhostParticle) {
    InspectableLinkedCellsContainer container({0, 0, 0}, {9, 9, 1}, reflecting, false, 3.0, 1.0);
    const forces::LennardJones force(1, 5, 3);

    // a line of particles along the lower y boundary
    for (int i = 0; i < 5; ++i) {
        container.emplaceBack({1.5 * (i + 1), 0.5, 0.0}, {0.0, 0.0, 0.0}, 1.0, i);
    }

    container.applyBoundaryConditions(force);

    // check the ghost particles are gone
    ASSERT_EQ(container.size(), 5);
    // check the force direction and size
    for (std::size_t i = 0; i < container.size(); ++i) {
        EXPECT_EQ(container.getConstHandle(i).getFX(), 0.0);
        EXPECT_EQ(container.getConstHandle(i).getFY(), reflective_force);
        EXPECT_EQ(container.getConstHandle(i).getFZ(), 0.0);
    }
}

// Test that a particle is not attracted to the boundary (or to the ghost particle). Creating a line of particles along
// a reflective boundary in a distance of more than 1/2*2^(1/6) sigma means when calling applyBoundaryCondition they
// should not have any force at all. The boundary shouldn't repel here and should never attract and
// applyBoundaryCondition shouldn't calculate any other forces.
TEST(ReflectiveBoundariesTest, noAttractionToGhostParticle) {
    InspectableLinkedCellsContainer container({0, 0, 0}, {9, 9, 1}, reflecting, false, 3.0, 1.0);
    const forces::LennardJones force(1, 5, 3);

    // a line of particles along the lower y boundary ( in the cutoff but not in the repulsive range of LJ)
    for (int i = 0; i < 5; ++i) {
        container.emplaceBack({1.5 * (i + 1), 1.0, 0.0}, {0.0, 0.0, 0.0}, 1.0, i);
    }

    container.applyBoundaryConditions(force);

    // check the ghost particles are gone
    ASSERT_EQ(container.size(), 5);
    // check no force was applied
    for (std::size_t i = 0; i < container.size(); ++i) {
        EXPECT_EQ(container.getConstHandle(i).getFX(), 0.0);
        EXPECT_EQ(container.getConstHandle(i).getFY(), 0.0);
        EXPECT_EQ(container.getConstHandle(i).getFZ(), 0.0);
    }
}

// Test that a particle is reflected from multiple directions in a corner. We place a particle  at equal distance from
// the boundaries in a corner of the domain and make sure the repulsive force points directly to the center of the
// domain.
TEST(ReflectiveBoundariesTest, reflectionFromMultipleDirections) {
    InspectableLinkedCellsContainer container({0, 0, 0}, {9, 9, 9}, reflecting, true, 3.0, 1.0);
    const forces::LennardJones force(1, 5, 3);

    // lower domain corner
    container.emplaceBack({0.5, 0.5, 0.5}, {0.0, 0.0, 0.0}, 1.0, 0);

    container.applyBoundaryConditions(force);

    // each boundary should push with the same force
    EXPECT_EQ(container.getConstHandle(0).getFX(), reflective_force);
    EXPECT_EQ(container.getConstHandle(0).getFY(), reflective_force);
    EXPECT_EQ(container.getConstHandle(0).getFZ(), reflective_force);
}
