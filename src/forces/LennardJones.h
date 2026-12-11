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
    double cutoff = -1;

   public:
    /**
     * Constructor allowing cutoff parameterization
     * @param cutoff Distance cutoff for the calculation
     */
    LennardJones(const double cutoff) : cutoff(cutoff) {}

    /**
     * Default constructor
     */
    LennardJones() = default;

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

        // Lorentz-Berthelot mixing
        const double sigma = (p1.getSigma() + p2.getSigma()) / 2;
        const double epsilon = p1.getSqrtEpsilon() * p2.getSqrtEpsilon();

        // power calls are expensive so use simple multiplication instead
        const double sigma2_over_r2 = sigma * sigma * (1 / r2);
        const double sigma6_over_r6 = sigma2_over_r2 * sigma2_over_r2 * sigma2_over_r2;

        return 24 * epsilon * (1 / r2) * (sigma6_over_r6 - 2 * sigma6_over_r6 * sigma6_over_r6) * diff;
    }
};

}  // namespace forces
