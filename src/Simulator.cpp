//
// Created by hutj on 25.10.26.
//

#include "Simulator.h"

#include <spdlog/spdlog.h>

#include "Temperature/Thermostat.h"
#include "utils/ArrayUtils.h"

Simulator::Simulator(ParticleContainer &particles_arg, std::unique_ptr<forces::PairwiseForce> pairwise_force_arg,
                     std::unique_ptr<forces::ForceField> force_field_arg, double delta_t_arg, double t_end_arg,
                     bool parallel_execution_arg [[maybe_unused]],
                     std::vector<std::unique_ptr<io::OutputWriter>> output_writers_arg, const Thermostat &thermostat)
    : particles(particles_arg),
      pairwise_force(std::move(pairwise_force_arg)),
      force_field(std::move(force_field_arg)),
      delta_t(delta_t_arg),
      t_end(t_end_arg),
      parallel_execution_enabled(parallel_execution_arg),
      output_writers(std::move(output_writers_arg)),
      thermostat(thermostat) {}

void Simulator::updateX() {
    for (auto &p : particles) {
        auto delta_x = delta_t * p.getV() + delta_t * delta_t / (2 * p.getM()) * p.getF();
        p.setX(p.getX() + delta_x);
    }
}

void Simulator::updateV() {
    for (auto &p : particles) {
        auto delta_v = delta_t / (2 * p.getM()) * (p.getOldF() + p.getF());
        p.setV(p.getV() + delta_v);
    }
}

void Simulator::runSimulation() {
    double current_time = 0;

    int iteration = 0;

    int total_iterations = static_cast<int>(round((t_end / delta_t)));

    if (thermostat.getThermostatActive()) {
        // Set brownian forces if no particles move
        if (!thermostat.doParticlesMove(0, particles.size())) {
            thermostat.applyBrownianMotions(0, particles.size());
        }
        // Update the velocities once, so the brownian motions are actually applied
        updateV();

        // Adjust the initial temperature straight up to the given initial temperature
        thermostat.applyInitialTemperature(0, particles.size());
    }

    // call updateF() once before the loop to set a real starting force and not 0 for the first iteration.
    particles.updateForce(*pairwise_force, *force_field);
    // record the initial state of the simulation regardless of output interval
    for (auto &writer : output_writers) {
        writer->onStep(particles, iteration, current_time);
    }

    for (iteration = 1; iteration <= total_iterations; iteration++) {
        updateX();
        particles.updateForce(*pairwise_force, *force_field);
        updateV();

        current_time = iteration * delta_t;

        for (auto &writer : output_writers) {
            writer->onStep(particles, iteration, current_time);
        }

        // Velocities are applied every n-th iteration
        if (iteration % thermostat.getNThermostat() == 0 && thermostat.getThermostatActive()) {
            thermostat.applyVelocityScaling(0, particles.size());
        }
    }

    for (auto &writer : output_writers) {
        writer->onEnd(particles);
    }
}