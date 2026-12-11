//
// Created by lukam on 06.12.26.
//

#ifndef MOLSIM_GROUPD_THERMOSTAT_H
#define MOLSIM_GROUPD_THERMOSTAT_H
#include <spdlog/spdlog.h>

#include "ParticleContainer/ParticleContainer.h"
#include "utils/ArrayUtils.h"

class Thermostat {
   private:
    /**
     * A reference to the AoS of the particles for fast velocity adjustments
     */
    ParticleData &data;

    /**
     * Defines, if the thermostat needs to respect the third dimension
     */
    bool third_dim;

    /**
     * Activates gradual velocity adjustment based on the formular (sqrt(temp_target/temp_current), is turned off by
     * default
     */
    bool gradual_velocity_scaling;

    /**
     * Initial temperature of the system, which is applied by the thermostat immediately after simulation start
     */
    double temperature_init;

    /**
     * n-th iteration step, at which the thermostat should be active
     */
    int n_thermostat;

    /**
     * The temperature, the thermostat should aim for, is set to temperature_init, if not defined
     */
    double temperature_target;

    /**
     * The step-width, at which the thermostat is allowed to change the temperature, is infinity, if not set
     */
    double temperature_delta;

    /**
     * Turns thermostat on/off, normally on
     */
    bool thermostat_active;

    /**
     * Calculates the temperature of all particles within the given range by the parameters based on the dimension
     * @param start_index Particle index, from which (inclusive) the temperature should be calculated
     * @param end_index Particle index, to which (exclusive) the temperature should be calculated
     * @return the calculated temperature
     */
    double calculateTemperatureWithin(const size_t &start_index, const size_t &end_index) const;

   public:
    /**
     * Generates a thermostat based on given parameters.
     * @param data A reference to the AoS of the particles for fast velocity adjustments
     * @param third_dim Defines, if the thermostat needs to respect the third dimension
     * @param gradual_velocity_scaling Activates gradual velocity adjustment based on the formular
     * (sqrt(temperature_target/temperature_current), is turned off by default
     * @param temperature_init Initial temperature of the system, which is applied by the thermostat immediately after
     * simulation start
     * @param n_thermostat n-th iteration step, at which the thermostat should be active
     * @param temperature_target The temperature, the thermostat should aim for, is set to temperature_init, if not
     * defined
     * @param temperature_delta The step-width, at which the thermostat is allowed to change the temperature, is
     * infinity, if not set
     * @param thermostat_active Turns thermostat on/off, normally on
     */
    explicit Thermostat(ParticleData &data, const bool third_dim, const bool gradual_velocity_scaling,
                        const double temperature_init, const int n_thermostat, const double temperature_target,
                        const double temperature_delta, const bool thermostat_active)
        : data(data),
          third_dim(third_dim),
          gradual_velocity_scaling(gradual_velocity_scaling),
          temperature_init(temperature_init),
          n_thermostat(n_thermostat),
          temperature_target(temperature_target),
          temperature_delta(temperature_delta),
          thermostat_active(thermostat_active) {
        if (temperature_init < 0 || temperature_target < 0 || temperature_delta < 0) {
            spdlog::error("Negative Temperature Values are not allowed (This simulation works unitless)");
            exit(1);
        }
    }

    /**
     * Applies the velocity scaling on all particles within the given range based on current temp / target temp /
     * dimension / temperature delta / gradual scaling setting
     * @param start_index Particle index, from which (inclusive) the velocity should be adjusted
     * @param end_index Particle index, to which (exclusive) the velocity should be adjusted
     */
    void applyVelocityScaling(const size_t &start_index, const size_t &end_index) const;

    /**
     * Applies a brownian force on all particles within the given range based on the Normal distributed around
     * sqrt(temperature_init/mass_i)
     * @param start_index Particle index, from which (inclusive) the brownian force should be applied
     * @param end_index Particle index, to which (exclusive) the brownian force should be applied
     */
    void applyBrownianMotions(const size_t &start_index, const size_t &end_index) const;

    /**
     * Applies the temperature_init directly to the system ignoring gradual scaling and temperature_delta
     * @param start_index Particle index, from which (inclusive) the temperature_init should be applied
     * @param end_index Particle index, to which (exclusive) the temperature_init should be applied
     */
    void applyInitialTemperature(const size_t &start_index, const size_t &end_index);

    /**
     * Checks whether there is any Particle movement within the range specified
     * @param start_index Particle index, from which (inclusive) the movement should be checked
     * @param end_index Particle index, to which (exclusive) the movement should be checked
     */
    bool doParticlesMove(const size_t &start_index, const size_t &end_index) const;

    /**
     * Getter for n_thermostat
     * @return n_thermostat
     */
    int getNThermostat() const;

    bool getThermostatActive() const { return thermostat_active; }
};
#endif  // MOLSIM_GROUPD_THERMOSTAT_H
