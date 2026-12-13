#pragma once

#include <array>
#include <cstddef>

#include "ConstParticleHandle.h"
#include "ParticleContainer/ParticleData.h"
#include "utils/ArrayUtils.h"

/**
 * This class provides efficient particle wise getters and setters to the ParticleContainer.
 * This class can be used in mutable iterators to change the ParticleData.
 * Should never be instantiated from outside and is only intended to be used in for-range loops.
 */
class ParticleHandle : public ConstParticleHandle {
   protected:
    /**
     * Non const pointer to the particle data this class references.
     * Needed because this class implements setters which change the content of the underlying container.
     */
    ParticleData *mutable_data;

    /**
     * Constructor of the ParticleHandle.
     * @param data Pointer to the particle data into which this object references
     * @param index Index of the referenced Particle
     */
    ParticleHandle(ParticleData *data, std::size_t index) : ConstParticleHandle(data, index), mutable_data(data) {}

   public:
    /**
     * Set the position of the particle.
     * @param x new position
     */
    void setX(const std::array<double, 3> &x) {
        mutable_data->position_x[index] = x[0];
        mutable_data->position_y[index] = x[1];
        mutable_data->position_z[index] = x[2];
    }

    /**
     * Set the velocity of the particle.
     * @param v new velocity
     */
    void setV(const std::array<double, 3> &v) {
        mutable_data->velocity_x[index] = v[0];
        mutable_data->velocity_y[index] = v[1];
        mutable_data->velocity_z[index] = v[2];
    }

    /**
     * Set the force on the particle.
     * @param f new force
     */
    void setF(const std::array<double, 3> &f) {
        mutable_data->force_x[index] = f[0];
        mutable_data->force_y[index] = f[1];
        mutable_data->force_z[index] = f[2];
    }

    /**
     * Set the force on the particle in the old time step.
     * @param old_f new force
     */
    void setOldF(const std::array<double, 3> &old_f) {
        mutable_data->old_force_x[index] = old_f[0];
        mutable_data->old_force_y[index] = old_f[1];
        mutable_data->old_force_z[index] = old_f[2];
    }

    /**
     * Set the sigma of this particle.
     * @param sigma new sigma
     */
    void setSigma(const double sigma) { mutable_data->sigma[index] = sigma; }

    /**
     * Set the sqrt_epsilon of this particle
     * @param sqrt_epsilon new square root of epsilon
     */
    void setSqrtEpsilon(const double sqrt_epsilon) { mutable_data->sqrt_epsilon[index] = sqrt_epsilon; }

    friend class ParticleIterator;
    friend class ParticleContainer;
};
