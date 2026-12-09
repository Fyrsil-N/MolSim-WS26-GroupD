//
// Created by hutj on 22.10.26.
//

#pragma once

#include <spdlog/spdlog.h>

#include <array>
#include <filesystem>
#include <string>

/**
 * enum for the different boundary conditions supported.
 * Currently only outflow or reflecting boundaries, later on also periodic
 */
enum BoundaryCondition { OUTFLOW, REFLECTING };

/**
 * enum for the different kinds of forces that can be used in the simulation.
 */
enum Forces { LENNARD_JONES, GRAVITY };

/**
 * Parameters for a simulation run
 */
struct SimulationParameters {
    /**
     * Path to the input_file with initial particle settings
     */
    std::string input_file;

    /**
     * Base name of the output file (if an output file is used). The basename is prefixed to all files generated.
     * eg. <output_file_basename>_0003.vtu
     */
    std::string output_file_basename = "MD_output";

    /**
     * Root directory for all outputs. For each run we then create a out_<i> subdirectory.
     */
    std::filesystem::path output_dir = "../output";

    /**
     * VTK output flag (xyz if false)
     */
    bool vtk_output = false;

    /**
     * The program generates an output state every output_interval iterations
     */
    int output_interval = 10;

    /**
     * log level for the execution (trace, debug, info, warn, err, critical, off)
     */
    spdlog::level::level_enum log_level = spdlog::level::info;

    /**
     * OpenMP activation flag (parallel execution if true)
     * Currently always false as we have removed the parallel implementation for now
     */
    bool omp_enabled = false;

    /**
     * Flag to activate a benchmark run (time the simulation using the PerformanceWriter)
     */
    bool benchmark_run = false;

    /**
     * Time step size of the simulation
     */
    double delta_t = 0.014;

    /**
     * End time of the simulation
     */
    double t_end = 1000;

    /**
     * Whether the third spatial dimension is enabled
     */
    bool third_dim = false;

    /**
     * Cut off radius for the linked cell algorithm.
     * Negative values mean we don't make use of the cutoff or linked cell implementation.
     */
    double r_cutoff = -1;

    /**
     * The simulation domain starts at these (x, y, z) coordinates.
     */
    std::array<double, 3> domain_anchor = {0, 0, -3};

    /**
     * Dimensions of the simulation Domain in (x,y,z) directions starting from the domain_anchor
     * Includes both inner and boundary cells not halo cells.
     */
    std::array<double, 3> domain_dimensions = {180, 90, 6};

    /**
     * Boundary condition for each face as [axis][side]: side 0 = lower face (smaller coordinate), 1 = upper face
     * z is only used / set if third_dim == true
     */
    std::array<std::array<BoundaryCondition, 2>, 3> boundary_conditions{};

    /**
     * force that should be applied to two particles in the simulation
     */
    Forces pair_force = LENNARD_JONES;

    /**
     * flag that enables constant gravitational attraction in the -y direction
     */
    bool gravity_field = false;

    /**
     * sigma parameter for the lennard jones force
     */
    double sigma = 1;

    /**
     * epsilon parameter for the lennard jones force
     */
    double epsilon = 5;

    /**
     * Temperature, which should hold for the start of the simulation
     */
    double temperature_init;

    /**
     * nth iteration, for which the thermostat should be applied
     */
    int n_thermostat;

    /**
     * The target temperature, to which the thermostat should adjust the average temperature, is equal to temperature_init if not set
     */
    double temperature_target;

    /**
     * Maximum temperature width, which the thermostat is allowed to be applied, infinity, if not set
     */
    double temperature_delta;

    /**
     * If set, the temperature is adjusted gradually and not straight up
     */
    bool gradual_velocity_scaling;

    /**
     * Turns the thermostat on/off, normally on
     */
    bool thermostat_active;
};