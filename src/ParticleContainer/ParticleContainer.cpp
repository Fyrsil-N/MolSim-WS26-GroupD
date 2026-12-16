//
// Created by hutj on 15.11.26.
//

#include "ParticleContainer.h"

#include <algorithm>
#include <functional>
#include <vector>

void ParticleContainer::reserve(std::size_t n) {
    data.position_x.reserve(n);
    data.position_y.reserve(n);
    data.position_z.reserve(n);

    data.velocity_x.reserve(n);
    data.velocity_y.reserve(n);
    data.velocity_z.reserve(n);

    data.force_x.reserve(n);
    data.force_y.reserve(n);
    data.force_z.reserve(n);

    data.old_force_x.reserve(n);
    data.old_force_y.reserve(n);
    data.old_force_z.reserve(n);

    data.masses.reserve(n);
    data.types.reserve(n);
    data.sigma.reserve(n);
    data.sqrt_epsilon.reserve(n);
}
void ParticleContainer::shrinkToFit() {
    data.position_x.shrink_to_fit();
    data.position_y.shrink_to_fit();
    data.position_z.shrink_to_fit();

    data.velocity_x.shrink_to_fit();
    data.velocity_y.shrink_to_fit();
    data.velocity_z.shrink_to_fit();

    data.force_x.shrink_to_fit();
    data.force_y.shrink_to_fit();
    data.force_z.shrink_to_fit();

    data.old_force_x.shrink_to_fit();
    data.old_force_y.shrink_to_fit();
    data.old_force_z.shrink_to_fit();

    data.masses.shrink_to_fit();
    data.types.shrink_to_fit();
    data.sigma.shrink_to_fit();
    data.sqrt_epsilon.shrink_to_fit();
}

void ParticleContainer::resize(size_t n) {
    data.position_x.resize(n);
    data.position_y.resize(n);
    data.position_z.resize(n);

    data.velocity_x.resize(n);
    data.velocity_y.resize(n);
    data.velocity_z.resize(n);

    data.force_x.resize(n);
    data.force_y.resize(n);
    data.force_z.resize(n);

    data.old_force_x.resize(n);
    data.old_force_y.resize(n);
    data.old_force_z.resize(n);

    data.masses.resize(n);
    data.types.resize(n);
    data.sigma.resize(n);
    data.sqrt_epsilon.resize(n);
}

void ParticleContainer::erase(long index) {
    data.position_x.erase(data.position_x.begin() + index);
    data.position_y.erase(data.position_y.begin() + index);
    data.position_z.erase(data.position_z.begin() + index);

    data.velocity_x.erase(data.velocity_x.begin() + index);
    data.velocity_y.erase(data.velocity_y.begin() + index);
    data.velocity_z.erase(data.velocity_z.begin() + index);

    data.force_x.erase(data.force_x.begin() + index);
    data.force_y.erase(data.force_y.begin() + index);
    data.force_z.erase(data.force_z.begin() + index);

    data.old_force_x.erase(data.old_force_x.begin() + index);
    data.old_force_y.erase(data.old_force_y.begin() + index);
    data.old_force_z.erase(data.old_force_z.begin() + index);

    data.masses.erase(data.masses.begin() + index);
    data.types.erase(data.types.begin() + index);
    data.sigma.erase(data.sigma.begin() + index);
    data.sqrt_epsilon.erase(data.sqrt_epsilon.begin() + index);
}

void ParticleContainer::deleteParticles(std::vector<size_t> &to_delete) {
    // sort in decreasing order so erasing one particle never shifts the indices that are still to be erased
    std::ranges::sort(to_delete, std::greater{});
    // make sure there are no duplicates that would cause bugs
    const auto duplicates = std::ranges::unique(to_delete);
    to_delete.erase(duplicates.begin(), duplicates.end());

    for (const size_t index : to_delete) {
        erase(static_cast<long>(index));
    }
}

void ParticleContainer::emplaceBack(const std::array<double, 3> &x_arg, const std::array<double, 3> &v_arg,
                                    double m_arg, int type, const double sigma, const double epsilon) {
    data.position_x.emplace_back(x_arg.at(0));
    data.position_y.emplace_back(x_arg.at(1));
    data.position_z.emplace_back(x_arg.at(2));

    data.velocity_x.emplace_back(v_arg.at(0));
    data.velocity_y.emplace_back(v_arg.at(1));
    data.velocity_z.emplace_back(v_arg.at(2));

    data.force_x.emplace_back(0.0);
    data.force_y.emplace_back(0.0);
    data.force_z.emplace_back(0.0);

    data.old_force_x.emplace_back(0.0);
    data.old_force_y.emplace_back(0.0);
    data.old_force_z.emplace_back(0.0);

    data.masses.emplace_back(m_arg);
    data.types.emplace_back(type);

    data.sigma.emplace_back(sigma);
    data.sqrt_epsilon.emplace_back(sqrt(epsilon));
}

std::size_t ParticleContainer::size() const {
    // The invariant that all component have the same size is given as creating particles only happens through
    // emplaceBack and that adds an entry to all six vectors so they won't fall out of sync
    return data.force_x.size();
}

bool ParticleContainer::empty() const { return size() == 0; }

void ParticleContainer::resetForces() {
    std::swap(data.old_force_x, data.force_x);
    std::swap(data.old_force_y, data.force_y);
    std::swap(data.old_force_z, data.force_z);
    std::ranges::fill(data.force_x, 0.0);
    std::ranges::fill(data.force_y, 0.0);
    std::ranges::fill(data.force_z, 0.0);
}