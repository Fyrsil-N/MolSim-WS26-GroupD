//
// Created by hutj on 15.11.26.
//

#include "ParticleContainer.h"

#include <algorithm>
#include <functional>
#include <vector>

void ParticleContainer::reserve(std::size_t n) {
    data.p_x.reserve(n);
    data.p_y.reserve(n);
    data.p_z.reserve(n);

    data.v_x.reserve(n);
    data.v_y.reserve(n);
    data.v_z.reserve(n);

    data.f_x.reserve(n);
    data.f_y.reserve(n);
    data.f_z.reserve(n);

    data.o_f_x.reserve(n);
    data.o_f_y.reserve(n);
    data.o_f_z.reserve(n);

    data.masses.reserve(n);
    data.types.reserve(n);
    data.sigma.reserve(n);
    data.sqrt_epsilon.reserve(n);
}
void ParticleContainer::shrinkToFit() {
    data.p_x.shrink_to_fit();
    data.p_y.shrink_to_fit();
    data.p_z.shrink_to_fit();

    data.v_x.shrink_to_fit();
    data.v_y.shrink_to_fit();
    data.v_z.shrink_to_fit();

    data.f_x.shrink_to_fit();
    data.f_y.shrink_to_fit();
    data.f_z.shrink_to_fit();

    data.o_f_x.shrink_to_fit();
    data.o_f_y.shrink_to_fit();
    data.o_f_z.shrink_to_fit();

    data.masses.shrink_to_fit();
    data.types.shrink_to_fit();
    data.sigma.shrink_to_fit();
    data.sqrt_epsilon.shrink_to_fit();
}

void ParticleContainer::erase(long index) {
    data.p_x.erase(data.p_x.begin() + index);
    data.p_y.erase(data.p_y.begin() + index);
    data.p_z.erase(data.p_z.begin() + index);

    data.v_x.erase(data.v_x.begin() + index);
    data.v_y.erase(data.v_y.begin() + index);
    data.v_z.erase(data.v_z.begin() + index);

    data.f_x.erase(data.f_x.begin() + index);
    data.f_y.erase(data.f_y.begin() + index);
    data.f_z.erase(data.f_z.begin() + index);

    data.o_f_x.erase(data.o_f_x.begin() + index);
    data.o_f_y.erase(data.o_f_y.begin() + index);
    data.o_f_z.erase(data.o_f_z.begin() + index);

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
    data.p_x.emplace_back(x_arg.at(0));
    data.p_y.emplace_back(x_arg.at(1));
    data.p_z.emplace_back(x_arg.at(2));

    data.v_x.emplace_back(v_arg.at(0));
    data.v_y.emplace_back(v_arg.at(1));
    data.v_z.emplace_back(v_arg.at(2));

    data.f_x.emplace_back(0.0);
    data.f_y.emplace_back(0.0);
    data.f_z.emplace_back(0.0);

    data.o_f_x.emplace_back(0.0);
    data.o_f_y.emplace_back(0.0);
    data.o_f_z.emplace_back(0.0);

    data.masses.emplace_back(m_arg);
    data.types.emplace_back(type);

    data.sigma.emplace_back(sigma);
    data.sqrt_epsilon.emplace_back(sqrt(epsilon));
}

std::size_t ParticleContainer::size() const {
    // The invariant that all component have the same size is given as creating particles only happens through
    // emplaceBack and that adds an entry to all six vectors so they won't fall out of sync
    return data.f_x.size();
}

bool ParticleContainer::empty() const { return size() == 0; }

void ParticleContainer::resetForces() {
    std::swap(data.o_f_x, data.f_x);
    std::swap(data.o_f_y, data.f_y);
    std::swap(data.o_f_z, data.f_z);
    std::ranges::fill(data.f_x, 0.0);
    std::ranges::fill(data.f_y, 0.0);
    std::ranges::fill(data.f_z, 0.0);
}