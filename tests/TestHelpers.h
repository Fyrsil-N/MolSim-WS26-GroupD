//
// Created by hutj on 23.11.26.
//

#pragma once

#include <gtest/gtest.h>

#include <array>
#include <initializer_list>
#include <set>
#include <utility>

#include "ParticleContainer/DirectSumContainer.h"
#include "ParticleContainer/LinkedCellContainer.h"
#include "ParticleContainer/utils/ConstParticleHandle.h"
#include "forces/PairwiseForce.h"

/**
 * Small helpers that are useful in multiple tests to make them more readable.
 */
namespace testHelpers {

/**
 * Particles can only be created via a container so this helper creates a container and fills it with particles at the
 * given positions. Each particle gets its own type so they can be told apart easily.
 * @param positions positions of the particles in insertion order
 * @return container holding the particles
 */
inline DirectSumContainer makeParticles(std::initializer_list<std::array<double, 3>> positions, double sigma = 1,
                                        double epsilon = 5) {
    DirectSumContainer container;
    container.reserve(positions.size());
    int type = 0;
    for (const auto &position : positions) {
        container.emplaceBack(position, {0.0, 0.0, 0.0}, 1.0, type++, sigma, epsilon);
    }
    return container;
}

// Expose the inner parts of the LinkedCellContainer so we can test them
class InspectableLinkedCellsContainer : public LinkedCellContainer {
   public:
    using LinkedCellContainer::LinkedCellContainer;

    using LinkedCellContainer::boundary_cells;
    using LinkedCellContainer::cell_counts;
    using LinkedCellContainer::cell_dimensions;
    using LinkedCellContainer::cellPositionToIndex;
    using LinkedCellContainer::forward_stencil;
    using LinkedCellContainer::halo_cells;
    using LinkedCellContainer::indexToCellPosition;
    using LinkedCellContainer::inner_cells;
    using LinkedCellContainer::isHaloCell;
    using LinkedCellContainer::periodic_cells;
    using ParticleContainer::data;
    using ParticleContainer::deleteParticles;
};

// Force that counts its calls and records every pair it is called with
class CallCountingForce : public forces::PairwiseForce {
   public:
    mutable int function_calls = 0;
    mutable std::set<std::pair<int, int>> pairs;

    std::array<double, 3> calculateForce(const ConstParticleHandle p1, const ConstParticleHandle p2) const override {
        function_calls++;
        // make sure we never call on equal particles
        EXPECT_NE(p1.getType(), p2.getType());
        // remember each pair we visited (no duplicates)
        if (p1.getType() < p2.getType()) {
            pairs.emplace(p1.getType(), p2.getType());
        } else {
            pairs.emplace(p2.getType(), p1.getType());
        }
        return {0.0, 0.0, 0.0};
    }
};

}  // namespace testHelpers
