#include <spdlog/spdlog.h>

#include <exception>
#include <filesystem>
#include <stdexcept>

#include "ParticleContainer/DirectSumContainer.h"
#include "ParticleContainer/LinkedCellContainer.h"
#include "ParticleContainer/ParticleContainer.h"
#include "Simulator.h"
#include "Temperature/Thermostat.h"
#include "cli/CommandLineInterface.h"
#include "forces/Gravity.h"
#include "forces/LennardJones.h"
#include "forces/PairwiseForce.h"
#include "io/input/InputError.h"
#include "io/input/InputReader.h"
#include "io/input/YamlReader.h"
#include "io/output/PerformanceWriter.h"
#include "io/output/ProgressWriter.h"
#include "io/output/VTKWriter.h"
#include "io/output/XYZWriter.h"
#include "spdlog/sinks/stdout_color_sinks.h"

namespace {
/**
 * Setup the OutputWriters matching the command line arguments.
 * @param params Simulation parameters which dictate which writers are used in the run
 * @return Vector of all OutputWriters to be used in the simulation
 */
std::vector<std::unique_ptr<io::OutputWriter>> setupOutputWriters(const SimulationParameters &params) {
    std::vector<std::unique_ptr<io::OutputWriter>> output_writers;

    // benchmark runs only allow for the PerformanceWriter
    if (params.benchmark_run) {
        output_writers.push_back(std::make_unique<io::PerformanceWriter>(params.omp_enabled));
        return output_writers;
    }

    output_writers.push_back(std::make_unique<io::ProgressWriter>(static_cast<int>(params.t_end / params.delta_t)));

    std::filesystem::create_directories(params.output_dir);

    std::filesystem::path out_dir = params.output_dir / (params.output_file_basename + "_0");
    for (int i = 0; std::filesystem::exists(out_dir); ++i) {
        out_dir = params.output_dir / (params.output_file_basename + "_" + std::to_string(i));
    }
    std::filesystem::create_directory(out_dir);
    spdlog::info("Outputting to {}.", std::filesystem::absolute(out_dir).string());

    const std::string out_name = (out_dir / params.output_file_basename).string();
    if (params.vtk_output) {
#ifdef ENABLE_VTK_OUTPUT
        output_writers.push_back(std::make_unique<io::VTKWriter>(params.output_interval, out_name));
#else  // safeguard, should never be reached (cli::parseArguments already rejects -v)
        throw std::logic_error("invalid flag -v set: VTK output is not available in this build");
#endif
    } else {
        output_writers.push_back(std::make_unique<io::XYZWriter>(params.output_interval, out_name));
    }

    return output_writers;
}
}  // namespace

int main(int argc, char *argv[]) {
    spdlog::set_default_logger(spdlog::stderr_color_mt("molsim"));

    // parse the command line arguments
    auto params = cli::parseArguments(argc, argv);
    if (!params) {
        return EXIT_FAILURE;
    }

    // set the log level
    spdlog::set_level(params->log_level);

    // Gracefully handle any exceptions -> just log the error and exit
    try {
        std::unique_ptr<io::InputReader> input_reader = std::make_unique<io::YamlReader>(params->input_file);

        // read in the simulation params with the yaml reader
        input_reader->readInSimulation(params.value());

        // set up the particle container. if a cutoff radius is set we use the direct sum otherwise the linked cells.
        // read in the particles into the container
        std::unique_ptr<ParticleContainer> container;
        if (params->r_cutoff > 0) {
            container =
                std::make_unique<LinkedCellContainer>(params->domain_anchor, params->domain_dimensions,
                                                      params->boundary_conditions, params->third_dim, params->r_cutoff);
            spdlog::info(
                "Using the faster linked cell algorithm. To change set the cutoff radius to a negative value.");
        } else {
            container = std::make_unique<DirectSumContainer>();
            spdlog::info("Using the faster linked cell algorithm since no valid cutoff radius has been set.");
        }

        input_reader->readInParticles(*container, params->third_dim);

        // set up the output methods
        std::vector<std::unique_ptr<io::OutputWriter>> output_writers = setupOutputWriters(params.value());

        // instantiate (and combine if necessary) the forces to be used in the simulation
        std::unique_ptr<forces::PairwiseForce> force;
        switch (params->pair_force) {
            case LENNARD_JONES:
                force = std::make_unique<forces::LennardJones>(params->r_cutoff);
                break;
            case GRAVITY:
                force = std::make_unique<forces::Gravity>();
                break;
            default:
                throw std::logic_error("Unknown force type");
        }

        auto grav = std::make_unique<forces::GravityField>(params->gravity_field);

        // disable in-simulation logging for benchmarks
        if (params->benchmark_run) {
            spdlog::warn("Running benchmark and disabling all following logs...");
            spdlog::set_level(spdlog::level::off);
        }

        // Claim a reference to the SoA of the particles, since the thermostat needs to perform a lot of operations on
        // it
        ParticleData *thermostat_particle_data = container->getParticleData();

        // Create the thermostat to pass it on to the Simulator
        auto thermostat = Thermostat(*thermostat_particle_data, params->third_dim, params->gradual_velocity_scaling,
                                     params->temperature_init, params->n_thermostat, params->temperature_target,
                                     params->temperature_delta, params->thermostat_active);

        // instantiate and start the Simulator
        Simulator simulator{*container,    std::move(force),    std::move(grav),           params->delta_t,
                            params->t_end, params->omp_enabled, std::move(output_writers), thermostat};
        spdlog::info("Hello from MolSim for PSE! Simulating for {0:d} iterations...",
                     static_cast<int>(params->t_end / params->delta_t));
        simulator.runSimulation();
        spdlog::info("Simulation complete. Terminating...");
    } catch (const io::InputError &e) {
        spdlog::error("{}", e.what());
        return EXIT_FAILURE;
    } catch (const std::exception &e) {
        spdlog::critical("unexpected error: {}", e.what());
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
