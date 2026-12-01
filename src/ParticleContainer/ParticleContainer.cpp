//
// Created by hutj on 15.11.26.
//

#include "ParticleContainer.h"

#include <algorithm>
#include <functional>
#include <vector>

void ParticleContainer::reserve(std::size_t n) {
    data.positions.reserve(n);
    data.velocities.reserve(n);
    data.forces.reserve(n);
    data.old_forces.reserve(n);
    data.masses.reserve(n);
    data.types.reserve(n);
}
void ParticleContainer::shrinkToFit() {
    data.positions.shrink_to_fit();
    data.velocities.shrink_to_fit();
    data.forces.shrink_to_fit();
    data.old_forces.shrink_to_fit();
    data.masses.shrink_to_fit();
    data.types.shrink_to_fit();
}

void ParticleContainer::erase(long index) {
    data.positions.erase(data.positions.begin() + index);
    data.velocities.erase(data.velocities.begin() + index);
    data.forces.erase(data.forces.begin() + index);
    data.old_forces.erase(data.old_forces.begin() + index);
    data.masses.erase(data.masses.begin() + index);
    data.types.erase(data.types.begin() + index);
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
                                    double m_arg, int type) {
    data.positions.emplace_back(x_arg);
    data.velocities.emplace_back(v_arg);
    data.forces.emplace_back(std::array<double, 3>{0.0, 0.0, 0.0});
    data.old_forces.emplace_back(std::array<double, 3>{0.0, 0.0, 0.0});
    data.masses.emplace_back(m_arg);
    data.types.emplace_back(type);
}

std::size_t ParticleContainer::size() const {
    // The invariant that all component have the same size is given as creating particles only happens through
    // emplaceBack and that adds an entry to all six vectors so they won't fall out of sync
    return data.positions.size();
}

bool ParticleContainer::empty() const { return size() == 0; }

void ParticleContainer::resetForces() {
    std::swap(data.old_forces, data.forces);
    std::ranges::fill(data.forces, std::array{0.0, 0.0, 0.0});
}