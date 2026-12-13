#pragma once

#include <array>
#include <vector>

/**
 * Struct-of-arrays storage of all particle properties. The entries at index i of all vectors belong to the same
 * particle. Owned by a ParticleContainer and References by the ParticleReferences.
 */
struct ParticleData {
    /**
     * Vectors of the particle positions (for each dimension one)
     */
    std::vector<double> position_x{};
    std::vector<double> position_y{};
    std::vector<double> position_z{};

    /**
     * Vectors of the particle velocities (for each dimension one)
     */
    std::vector<double> velocity_x{};
    std::vector<double> velocity_y{};
    std::vector<double> velocity_z{};

    /**
     * Vectors of the effective forces on the particles (for each dimension one)
     */
    std::vector<double> force_x{};
    std::vector<double> force_y{};
    std::vector<double> force_z{};

    /**
     * Vectors of the effective forces on the particles (for each dimension one)
     */
    std::vector<double> old_force_x{};
    std::vector<double> old_force_y{};
    std::vector<double> old_force_z{};

    /**
     * Masses of th particles
     */
    std::vector<double> masses{};

    /**
     * Type of the particles. Use it for whatever you want (e.g. to separate
     * molecules belonging to different bodies, matters, and so on)
     */
    std::vector<int> types{};

    /**
     * Lennard Jones sqrt_epsilon and sigma parameters
     */
    std::vector<double> sigma{};
    std::vector<double> sqrt_epsilon{};
};
