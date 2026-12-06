//
// Created by fmathis on 02/11/2026.
//

#pragma once
#include "PairwiseForce.h"
#include "utils/ArrayUtils.h"

namespace forces {

/**
 * This class implements the computation of Lennard Jones forces between two particles.
 */
class LennardJones : public PairwiseForce {
   protected:
    double sigma_sq;
    double epsilon;
    double cutoff = -1;

   public:
    /**
     * Constructor allowing force parameterization
     * @param sigma Distance where LJ(sigma) = 0
     * @param epsilon Depth of potential well
     * @param cutoff Distance cutoff for the calculation
     */
    LennardJones(const double sigma, const double epsilon, const double cutoff)
        : sigma_sq(sigma * sigma), epsilon(epsilon), cutoff(cutoff) {}

    /**
     * Constructor allowing force parameterization
     * @param sigma Distance where LJ(sigma) = 0
     * @param epsilon Depth of potential well
     */
    LennardJones(const double sigma, const double epsilon) : sigma_sq(sigma * sigma), epsilon(epsilon) {}

    /**
     * Compute the Lennard-Jones force on p1 exerted by p2.
     * If a cutoff > 0 is set particles with a distance greater the cutoff get a force = 0.
     * @param p1 particle 1
     * @param p2 particle 2
     * @return Lennard-Jones potential on p1 exerted by p2 in 3D space
     */
    inline std::array<double, 3> calculateForce(const ConstParticleHandle p1,
                                                const ConstParticleHandle p2) const override {
        // @TODO make this function inlinable (currently the interface blocks that)
        const std::array<double, 3> diff = {p2.getPX() - p1.getPX(), p2.getPY() - p1.getPY(), p2.getPZ() - p1.getPZ()};
        const double r2 = ArrayUtils::squaredL2Norm(diff);

        if (cutoff > 0 && r2 > cutoff * cutoff) {
            return {0, 0, 0};
        }

        // power calls are expensive so use simple multiplication instead
        const double sigma2_over_r2 = sigma_sq * (1 / r2);
        const double sigma6_over_r6 = sigma2_over_r2 * sigma2_over_r2 * sigma2_over_r2;

        return 24 * epsilon * (1 / r2) * (sigma6_over_r6 - 2 * sigma6_over_r6 * sigma6_over_r6) * diff;
    }
};

}  // namespace forces
