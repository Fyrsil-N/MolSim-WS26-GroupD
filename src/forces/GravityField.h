//
// Created by fmathis on 03/12/2026.
//

#pragma once

#include "ParticleContainer/utils/ConstParticleHandle.h"

namespace forces {

/**
 * This class implements constant gravitational attraction in the -y direction.
 */
class GravityField {
   public:
    /**
     * Calculates the force to be applied to a specific particle
     * @param particle the particle to apply gravitational attraction to
     * @return the force to be applied to the particle
     */
    static inline std::array<double, 3> calculateGravity(const ConstParticleHandle &particle) {
        return {0, -9.81 * particle.getM(), 0};
    }
};

}  // namespace forces