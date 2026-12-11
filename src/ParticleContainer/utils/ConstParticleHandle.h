#pragma once

#include <cstddef>

#include "ParticleContainer/ParticleData.h"

/**
 * This class provides efficient particle wise getters to the ParticleData.
 * This class can be used in const iterators as it cannot write to the ParticleContainer.
 * Should never be instantiated from outside and is only intended to be used in for-range loops.
 */
class ConstParticleHandle {
   protected:
    /**
     * Pointer to the particle data into which this object references
     */
    const ParticleData *const_data;

    /**
     * Index of the referenced Particle
     */
    std::size_t index;

    /**
     * Constructor of the ParticleHandle.
     * @param data Pointer to the particle data into which this object references
     * @param index Index of the referenced Particle
     */
    ConstParticleHandle(const ParticleData *data, std::size_t index) : const_data(data), index(index) {}

   public:
    /**
     * Get the x-position of the particle.
     * @return the position on the x-axis in space
     */
    double getPX() const { return const_data->p_x[index]; }

    /**
     * Get the y-position of the particle.
     * @return the position on the y-axis in space
     */
    double getPY() const { return const_data->p_y[index]; }

    /**
     * Get the z-position of the particle.
     * @return the position on the z-axis in space
     */
    double getPZ() const { return const_data->p_z[index]; }

    /**
     * Get the x-velocity of the particle.
     * @return the velocity on the x-axis in space
     */
    double getVX() const { return const_data->v_x[index]; }

    /**
     * Get the y-velocity of the particle.
     * @return the velocity on the y-axis in space
     */
    double getVY() const { return const_data->v_y[index]; }

    /**
     * Get the z-velocity of the particle.
     * @return the velocity on the z-axis in space
     */
    double getVZ() const { return const_data->v_z[index]; }

    /**
     * Get the current x-force on the particle.
     * @return the current force on the particle on the x-axis in space
     */
    double getFX() const { return const_data->f_x[index]; }

    /**
     * Get the current y-force on the particle.
     * @return the current force on the particle on the y-axis in space
     */
    double getFY() const { return const_data->f_y[index]; }

    /**
     * Get the current z-force on the particle.
     * @return the current force on the particle on the z-axis in space
     */
    double getFZ() const { return const_data->f_z[index]; }

    /**
     * Get the x-force on the particle in the old time step.
     * @return the x-force in 3D space
     */
    double getOFX() const { return const_data->o_f_x[index]; }

    /**
     * Get the y-force on the particle in the old time step.
     * @return the y-force in 3D space
     */
    double getOFY() const { return const_data->o_f_y[index]; }

    /**
     * Get the z-force on the particle in the old time step.
     * @return the z-force in 3D space
     */
    double getOFZ() const { return const_data->o_f_z[index]; }

    /**
     * Get the mass of the particle.
     * @return the mass
     */
    double getM() const { return const_data->masses[index]; }

    /**
     * Get the type of the particle.
     * @return the type
     */
    int getType() const { return const_data->types[index]; }

    /**
     * Get the Lennard Jones sigma parameter
     * @return sigma
     */
    double getSigma() const { return const_data->sigma[index]; }

    /**
     * Get the Lennard Jones epsilon parameter
     * @return epsilon
     */
    double getSqrtEpsilon() const { return const_data->sqrt_epsilon[index]; }

    friend class ConstParticleIterator;
    friend class ParticleContainer;
};
