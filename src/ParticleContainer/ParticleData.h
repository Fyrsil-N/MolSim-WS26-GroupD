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
    std::vector<double> p_x{};
    std::vector<double> p_y{};
    std::vector<double> p_z{};

    /**
     * Vectors of the particle velocities (for each dimension one)
     */
    std::vector<double> v_x{};
    std::vector<double> v_y{};
    std::vector<double> v_z{};

    /**
     * Vectors of the effective forces on the particles (for each dimension one)
     */
    std::vector<double> f_x{};
    std::vector<double> f_y{};
    std::vector<double> f_z{};

    /**
     * Vectors of the effective forces on the particles (for each dimension one)
     */
    std::vector<double> o_f_x{};
    std::vector<double> o_f_y{};
    std::vector<double> o_f_z{};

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
