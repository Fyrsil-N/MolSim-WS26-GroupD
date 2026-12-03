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
    container.updateForce(force);

    // check that the halo particle is gone and didn't act on the inner one
    // if the halo is gone there is no pair of particles and so no force computation
    ASSERT_EQ(container.size(), 1);
    EXPECT_EQ(container.getConstHandle(0).getType(), 0);
    EXPECT_EQ(force.function_calls, 0);
}
