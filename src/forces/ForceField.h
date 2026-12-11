//
// Created by fmathis on 07/12/2026.
//

#pragma once

#include "ParticleContainer/utils/ConstParticleHandle.h"

/**
 * Namespace forces groups types of forces that can act on particles.
 */
namespace forces {

/**
 * This is an Interface to group all types of forces that act on every particle individually.
 */
class ForceField {
   public:
    virtual ~ForceField() = default;

    /**
     * General Interface to compute the force field's force.
     * @param p particle
     * @return the force on p1 caused by the force field as a Vector in 3D space
     */
    virtual std::array<double, 3> calculateForce(ConstParticleHandle p) const = 0;
};

}  // namespace forces