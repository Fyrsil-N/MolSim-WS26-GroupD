//
// Created by hutj on 15.11.26.
//

#include "LinkedCellContainer.h"

#include <algorithm>
#include <cmath>

#include "SimulationParameters.h"
#include "forces/GravityField.h"

LinkedCellContainer::LinkedCellContainer(const std::array<double, 3> &domain_anchor,
                                         const std::array<double, 3> &domain_dimensions,
                                         const std::array<std::array<BoundaryCondition, 2>, 3> &boundary_conditions,
                                         const bool third_dim, const double r_cutoff)
    : domain_anchor(domain_anchor),
      domain_dimensions(domain_dimensions),
      boundary_conditions(boundary_conditions),
      third_dim(third_dim) {
    for (size_t i = 0; i < domain_dimensions.size(); ++i) {
        const int inner_count = std::max(static_cast<int>(domain_dimensions[i] / r_cutoff), 1);
        cell_dimensions[i] = domain_dimensions[i] / inner_count;
        // add halo cells
        cell_counts[i] = inner_count + 2;
    }
    // without a third dimension we have exactly one cell in z direction with an (arbitrary) size of r_cutoff
    // with only 2D all particles should be in the same plane so the size of the cell won't matter.
    if (!third_dim) {
        cell_counts[2] = 1;
        cell_dimensions[2] = r_cutoff;
    }

    // create one empty particle index vector per cell (including the halo cells)
    const int cell_count = cell_counts[0] * cell_counts[1] * cell_counts[2];
    cells.resize(cell_count);

    // collect the inner cells and halo cells and boundary cells separately to make calculations easier later on
    // a cell is a halo cell if any of its dimensions has -1 or cell_counts - 2
    // a cell is a boundary cell if any of its dimensions has 0 or cell_counts - 3
    // In 2D we don't collect any halo or boundary for the z axis
    const size_t dims = third_dim ? 3 : 2;

    for (size_t cell_index = 0; cell_index < cells.size(); ++cell_index) {
        const std::array<int, 3> position = indexToCellPosition(cell_index);

        if (isHaloCell(cell_index)) {
            for (size_t axis = 0; axis < dims; ++axis) {
                if (position[axis] == -1) {
                    halo_cells[axis][0].push_back(cell_index);
                } else if (position[axis] == cell_counts[axis] - 2) {
                    halo_cells[axis][1].push_back(cell_index);
                }
            }
        } else {
            inner_cells.push_back(cell_index);
            for (size_t axis = 0; axis < dims; ++axis) {
                if (position[axis] == 0) {
                    boundary_cells[axis][0].push_back(cell_index);
                }
                if (position[axis] == cell_counts[axis] - 3) {
                    boundary_cells[axis][1].push_back(cell_index);
                }
            }
            const std::array<double, 3> shift = periodicShift(position);
            if (shift[0] != 0 || shift[1] != 0 || shift[2] != 0) {
                periodic_cells.push_back(cell_index);
            }
        }
    }

    // build the stencil we will use to make newton's third law possible
    // these are indices into the cells vector to avoid having another loop in the force update
    const int max_dz = third_dim ? 1 : 0;

    for (int dz = -max_dz; dz <= max_dz; ++dz) {
        for (int dy = -1; dy <= 1; ++dy) {
            for (int dx = -1; dx <= 1; ++dx) {
                // the stencils are all the cells with a positive offset since we build a forward stencil
                const int offset = dx + cell_counts[0] * dy + cell_counts[0] * cell_counts[1] * dz;
                if (offset > 0) {
                    forward_stencil.push_back(static_cast<std::size_t>(offset));
                }
            }
        }
    }
}

void LinkedCellContainer::sortParticles() {
    // delete the old entries
    for (auto &cell : cells) {
        cell.clear();
    }
    // iterate over the position of all particles and store their index to assign them to the cell they are in
    for (std::size_t i = 0; i < data.position_x.size(); ++i) {
        sortParticle(i);
    }
}

void LinkedCellContainer::sortParticle(size_t i) {
    std::array<int, 3> cell_position{};
    const int tmp_x = static_cast<int>(std::floor((data.position_x[i] - domain_anchor[0]) / cell_dimensions[0]));
    const int tmp_y = static_cast<int>(std::floor((data.position_y[i] - domain_anchor[1]) / cell_dimensions[1]));
    const int tmp_z = static_cast<int>(std::floor((data.position_z[i] - domain_anchor[2]) / cell_dimensions[2]));
    // clamp to cells that exist so we can at most write in the halo
    cell_position[0] = std::clamp(tmp_x, -1, cell_counts[0] - 2);
    cell_position[1] = std::clamp(tmp_y, -1, cell_counts[1] - 2);
    if (third_dim) {
        cell_position[2] = std::clamp(tmp_z, -1, cell_counts[2] - 2);
    } else {
        cell_position[2] = 0;
    }
    cells[cellPositionToIndex(cell_position)].push_back(i);
}

void LinkedCellContainer::updateForce(const forces::PairwiseForce &force, const forces::ForceField &field) {
    resetForces();
    sortParticles();

    // apply the boundary conditions
    std::vector<size_t> to_delete;

    // outflow deletes all halo cells of that face
    // reflection applies forces to keep the cells in the domain so this has to happen here after the forces get reset.
    for (size_t axis = 0; axis < 3; ++axis) {
        for (size_t direction = 0; direction < 2; ++direction) {
            if (boundary_conditions[axis][direction] == OUTFLOW) {
                applyOutflow(axis, direction, to_delete);
            } else if (boundary_conditions[axis][direction] == REFLECTING) {
                applyOutflow(axis, direction, to_delete);
                applyReflection(axis, direction, to_delete, force);
            }
        }
    }

    // delete any particles we need to for example from the outflow
    deleteParticles(to_delete);
    sortParticles();

    const size_t real_particles = size();

    // periodic boundary conditions first wrap the particles in the halos into the boundary cells of the opposing face
    // then ghost particles are added to all the halo faces with periodic boundaries so the forces are periodic
    applyPeriodic();

    // compute the force of particles using a forward stencil and newtons third law.
    for (size_t cell = 0; cell < cells.size(); ++cell) {
        applyForcesInCell(cells[cell], force, field);
        for (const auto offset : forward_stencil) {
            if (cell + offset < cells.size()) {
                applyForcesBetweenCells(cells[cell], cells[cell + offset], force);
            }
        }
    }

    // remove ghost cells in the halos (from the periodic boundary conditions)
    resize(real_particles);
}

void LinkedCellContainer::applyForcesInCell(const std::vector<size_t> &cell, const forces::PairwiseForce &force,
                                            const forces::ForceField &field) {
    for (size_t i = 0; i < cell.size(); ++i) {
        ParticleHandle p_i = getHandle(cell[i]);
        p_i.setF(p_i.getF() + field.calculateForce(p_i));
        for (size_t j = i + 1; j < cell.size(); ++j) {
            ParticleHandle p_j = getHandle(cell[j]);
            const std::array<double, 3> delta_f = force.calculateForce(p_i, p_j);
            p_i.setF(p_i.getF() + delta_f);
            p_j.setF(p_j.getF() - delta_f);
        }
    }
}

void LinkedCellContainer::applyForcesBetweenCells(const std::vector<size_t> &cell_1, const std::vector<size_t> &cell_2,
                                                  const forces::PairwiseForce &force) {
    for (const size_t i : cell_1) {
        ParticleHandle p_i = getHandle(i);
        for (const size_t j : cell_2) {
            ParticleHandle p_j = getHandle(j);
            const std::array<double, 3> delta_f = force.calculateForce(p_i, p_j);
            p_i.setF(p_i.getF() + delta_f);
            p_j.setF(p_j.getF() - delta_f);
        }
    }
}

void LinkedCellContainer::applyOutflow(size_t axis, size_t direction, std::vector<size_t> &to_delete) const {
    for (const size_t cell : halo_cells[axis][direction]) {
        for (const size_t part : cells[cell]) {
            to_delete.push_back(part);
        }
    }
}

void LinkedCellContainer::applyReflection(size_t axis, size_t direction, std::vector<size_t> &to_delete,
                                          const forces::PairwiseForce &force) {
    emplaceBack({}, {0, 0, 0}, 1, 0);
    size_t ghost_index = size() - 1;
    to_delete.push_back(ghost_index);
    ParticleHandle ghost = getHandle(ghost_index);

    const double wall_coord =
        domain_anchor[axis] + (direction == 0 ? 0.0 : (cell_counts[axis] - 2) * cell_dimensions[axis]);
    const double repulsion_factor = std::pow(2, 1. / 6.);

    for (auto cell_index : boundary_cells[axis][direction]) {
        for (const size_t part : cells[cell_index]) {
            ParticleHandle particle = getHandle(part);
            std::array<double, 3> ghost_coords = particle.getX();
            // check if the particle is so close to the boundary there is repulsion otherwise skip

            if (2 * std::abs(ghost_coords[axis] - wall_coord) > repulsion_factor * particle.getSigma()) {
                continue;
            }
            // mirror the particle at the wall
            ghost_coords[axis] = 2 * wall_coord - ghost_coords[axis];
            ghost.setX(ghost_coords);
            ghost.setSigma(particle.getSigma());
            ghost.setSqrtEpsilon(particle.getSqrtEpsilon());
            particle.setF(particle.getF() + force.calculateForce(particle, ghost));
        }
    }
}

void LinkedCellContainer::applyPeriodic() {
    const size_t dims = third_dim ? 3 : 2;

    // 1. all particles that are in the halo (from the last position update) go into the opposing boundary
    // after this step all the particles are where they should be in the legal boundary
    for (size_t axis = 0; axis < dims; ++axis) {
        for (size_t direction = 0; direction < 2; ++direction) {
            if (boundary_conditions[axis][direction] != PERIODIC) {
                continue;
            }
            for (const auto cell_index : halo_cells[axis][direction]) {
                for (const size_t particle_index : cells[cell_index]) {
                    auto particle = getHandle(particle_index);
                    auto position = particle.getX();
                    const auto d = std::floor((position[axis] - domain_anchor[axis]) / domain_dimensions[axis]);
                    position[axis] -= d * domain_dimensions[axis];
                    particle.setX(position);
                    sortParticle(particle_index);
                }
                cells[cell_index].clear();
            }
        }
    }

    // 2. every particle in a boundary cell neighboring one or more periodic boundaries gets a shifted copy in all the
    // corresponding and opposing halo cells
    for (const auto cell_index : periodic_cells) {
        const std::array<double, 3> shift = periodicShift(indexToCellPosition(cell_index));
        const bool x = shift[0] != 0;
        const bool y = shift[1] != 0;
        const bool z = shift[2] != 0;

        for (const size_t particle_index : cells[cell_index]) {
            if (x) {
                add_ghost(particle_index, {shift[0], 0, 0});
            }
            if (y) {
                add_ghost(particle_index, {0, shift[1], 0});
            }
            if (z) {
                add_ghost(particle_index, {0, 0, shift[2]});
            }
            if (x && y) {
                add_ghost(particle_index, {shift[0], shift[1], 0});
            }
            if (x && z) {
                add_ghost(particle_index, {shift[0], 0, shift[2]});
            }
            if (y && z) {
                add_ghost(particle_index, {0, shift[1], shift[2]});
            }
            if (x && y && z) {
                add_ghost(particle_index, shift);
            }
        }
    }
}

std::array<double, 3> LinkedCellContainer::periodicShift(const std::array<int, 3> &cell_position) const {
    std::array<double, 3> shift{};
    const size_t dims = third_dim ? 3 : 2;
    for (size_t axis = 0; axis < dims; ++axis) {
        if (boundary_conditions[axis][0] != PERIODIC) {
            continue;
        }
        if (cell_position[axis] == 0) {
            shift[axis] = domain_dimensions[axis];
        } else if (cell_position[axis] == cell_counts[axis] - 3) {
            shift[axis] = -domain_dimensions[axis];
        }
    }
    return shift;
}

void LinkedCellContainer::add_ghost(const size_t particle_index, const std::array<double, 3> &shift) {
    const ConstParticleHandle particle = getConstHandle(particle_index);
    const std::array<double, 3> position = particle.getX() + shift;

    // add the new ghost particle (the epsilon would get sqrt again so set it directly)
    const double sqrt_epsilon = particle.getSqrtEpsilon();
    emplaceBack(position, {0, 0, 0}, particle.getM(), particle.getType(), particle.getSigma());

    const size_t ghost_index = size() - 1;
    getHandle(ghost_index).setSqrtEpsilon(sqrt_epsilon);
    sortParticle(ghost_index);
}
