//
// Created by lukam on 06.12.26.
//

#include "Thermostat.h"

#include <cmath>

#include "utils/MaxwellBoltzmannDistribution.h"

double Thermostat::calculateTemperatureWithin(const size_t &start_index, const size_t &end_index) const {
    double kinetic_energy = 0.0;
    for (size_t i = start_index; i < end_index; i++) {
        const std::array<double, 3> tmp_velocity = {data.velocity_x[i], data.velocity_y[i], data.velocity_z[i]};
        kinetic_energy += data.masses[i] / 2 * ArrayUtils::squaredL2Norm(tmp_velocity);
    }
    return kinetic_energy * 2 / static_cast<double>((third_dim ? 3 : 2) * data.velocity_x.size());
}

void Thermostat::applyVelocityScaling(const size_t &start_index, const size_t &end_index) const {
    double scaling_factor = 1.0;
    double current_temp = calculateTemperatureWithin(start_index, end_index);
    if (!gradual_velocity_scaling) {
        scaling_factor = temperature_target / current_temp;
        if (std::abs(current_temp - current_temp * scaling_factor) > temperature_delta) {
            if (scaling_factor > 1) {
                scaling_factor = (current_temp + temperature_delta) / current_temp;
            } else {
                scaling_factor = (current_temp - temperature_delta) / current_temp;
            }
        }
        scaling_factor = sqrt(scaling_factor);
    } else {
        scaling_factor = std::sqrt(temperature_target / current_temp);
        if (std::abs(current_temp - (current_temp * scaling_factor)) > temperature_delta) {
            if (scaling_factor > 1) {
                scaling_factor = (current_temp + temperature_delta) / current_temp;
            } else {
                scaling_factor = (current_temp - temperature_delta) / current_temp;
            }
        }
        scaling_factor = sqrt(scaling_factor);
    }

    for (size_t i = start_index; i < end_index; i++) {
        data.velocity_x[i] *= scaling_factor;
        data.velocity_y[i] *= scaling_factor;
        data.velocity_z[i] *= scaling_factor;
    }
}

void Thermostat::applyBrownianMotions(const size_t &start_index, const size_t &end_index) const {
    for (size_t i = start_index; i < end_index; i++) {
        std::array<double, 3> brownian_velocities =
            maxwellBoltzmannDistributedVelocity(std::sqrt(temperature_init / data.masses[i]), third_dim ? 3 : 2);
        data.velocity_x[i] += brownian_velocities[0];
        data.velocity_y[i] += brownian_velocities[1];
        data.velocity_z[i] += brownian_velocities[2];
    }
}

bool Thermostat::doParticlesMove(const size_t &start_index, const size_t &end_index) const {
    return calculateTemperatureWithin(start_index, end_index) != 0;
}
int Thermostat::getNThermostat() const { return n_thermostat; }