//
// Created by fmathis on 03/12/2026.
//

#pragma once

#include "ForceField.h"
#include "ParticleContainer/utils/ConstParticleHandle.h"

namespace forces {

/**
 * This class implements constant gravitational attraction in the -y direction.
 */
class GravityField : public ForceField {
protected:
    double g;

   public:
    /**
     * Constructor parametrizing g
     * @param g the value for g
     */
    explicit GravityField(const double g): g(g) {}

    /**
     * Calculates the force to be applied to a specific particle
     * @param p the particle to apply gravitational attraction to
     * @return the force to be applied to the particle
     */
    std::array<double, 3> calculateForce(ConstParticleHandle p) const override {
        return {0, g * p.getM(), 0};
    }
};

}  // namespace forces