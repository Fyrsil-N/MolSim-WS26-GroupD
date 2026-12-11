//
// Created by hutj on 25.10.26.
//

#include "Simulator.h"

#include <spdlog/spdlog.h>

#include "Temperature/Thermostat.h"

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

void Simulator::updateX() const {
    for (auto &p : particles) {
        const auto delta_px = delta_t * p.getVX() + delta_t * delta_t / (2 * p.getM()) * p.getFX();
        const auto delta_py = delta_t * p.getVY() + delta_t * delta_t / (2 * p.getM()) * p.getFY();
        const auto delta_pz = delta_t * p.getVZ() + delta_t * delta_t / (2 * p.getM()) * p.getFZ();
        p.setPX(p.getPX() + delta_px);
        p.setPY(p.getPY() + delta_py);
        p.setPZ(p.getPZ() + delta_pz);
    }
}

void Simulator::updateV() const {
    for (auto &p : particles) {
        const auto delta_vx = delta_t / (2 * p.getM()) * (p.getOFX() + p.getFX());
        const auto delta_vy = delta_t / (2 * p.getM()) * (p.getOFY() + p.getFY());
        const auto delta_vz = delta_t / (2 * p.getM()) * (p.getOFZ() + p.getFZ());
        p.setVX(p.getVX() + delta_vx);
        p.setVY(p.getVY() + delta_vy);
        p.setVZ(p.getVZ() + delta_vz);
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