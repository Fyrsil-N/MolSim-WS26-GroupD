#pragma once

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
     * Set the x-position of the particle.
     * @param x new position on x-Axis
     */
    void setPX(const double &x) const { mutable_data->p_x[index] = x; }

    /**
     * Set the y-position of the particle.
     * @param y new position on y-Axis
     */
    void setPY(const double &y) const { mutable_data->p_y[index] = y; }

    /**
     * Set the z-position of the particle.
     * @param z new position on z-Axis
     */
    void setPZ(const double &z) const { mutable_data->p_z[index] = z; }

    /**
     * Set the x-velocity of the particle.
     * @param x new velocity on x-Axis
     */
    void setVX(const double &x) const { mutable_data->v_x[index] = x; }

    /**
     * Set the y-velocity of the particle.
     * @param y new velocity on y-Axis
     */
    void setVY(const double &y) const { mutable_data->v_y[index] = y; }

    /**
     * Set the z-velocity of the particle.
     * @param z new velocity on z-Axis
     */
    void setVZ(const double &z) const { mutable_data->v_z[index] = z; }

    /**
     * Set the force on the particle along the x-Axis.
     * @param x new force along the x-Axis
     */
    void setFX(const double &x) const { mutable_data->f_x[index] = x; }

    /**
     * Set the force on the particle along the y-Axis.
     * @param y new force along the y-Axis
     */
    void setFY(const double &y) const { mutable_data->f_y[index] = y; }

    /**
     * Set the force on the particle along the z-Axis.
     * @param z new force along the z-Axis
     */
    void setFZ(const double &z) const { mutable_data->f_z[index] = z; }

    /**
     * Set the force on the particle in the old time step along the x-Axis.
     * @param x new force along the x-Axis
     */
    void setOFX(const double &x) const { mutable_data->o_f_x[index] = x; }

    /**
     * Set the force on the particle in the old time step along the y-Axis.
     * @param y new force along the y-Axis
     */
    void setOFY(const double &y) const { mutable_data->o_f_y[index] = y; }

    /**
     * Set the force on the particle in the old time step along the z-Axis.
     * @param z new force along the z-Axis
     */
    void setOFZ(const double &z) const { mutable_data->o_f_z[index] = z; }

    friend class ParticleIterator;
    friend class ParticleContainer;
};
