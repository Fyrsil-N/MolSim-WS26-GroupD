//
// Created by hutj on 22.10.26.
//

#pragma once

#include <array>
#include <cstddef>

#include "ParticleContainer.h"

/**
 * This version of the ParticleContainer implements calculating the forces for the particles via the direct n^2 loop
 */
class DirectSumContainer : public ParticleContainer {
   public:
    /**
     * Calculate the forces on the particles in the next timestep.
     * First move force into old_force, then compute the pairwise force between every unique particle pair and add them
     * together.
     * @param force PairwiseForce that acts between all pairs of unique particles
     * @param field ForceField that acts on every individual particle
     */
    void updateForce(const forces::PairwiseForce &force, const forces::ForceField &field) override {
        const std::size_t n = size();

        resetForces();

        // compute all pairwise forces and add them to each particles force
        // optimization: set both particles force at the same time (newtons third law)
        // The force calculation was moved to the ParticleContainer Header to allow for parallel force calculation
        for (std::size_t i = 0; i < n; ++i) {
            ParticleHandle p_i = getHandle(i);
            p_i.setF(p_i.getF() + field.calculateForce(static_cast<ConstParticleHandle>(p_i)));

            for (std::size_t j = i + 1; j < n; ++j) {
                ParticleHandle p_j = getHandle(j);
                const std::array<double, 3> delta_f = force.calculateForce(p_i, p_j);
                p_i.setF(p_i.getF() + delta_f);
                p_j.setF(p_j.getF() - delta_f);
            }
        }
    }
};