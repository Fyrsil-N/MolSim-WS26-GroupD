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
                                         const bool third_dim, const double r_cutoff, const double sigma,
                                         const bool gravity_field)
    : domain_anchor(domain_anchor),
      boundary_conditions(boundary_conditions),
      third_dim(third_dim),
      gravity_field(gravity_field) {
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

    // 2^(1/6) * sigma
    repulsion_distance = std::pow(2, 1. / 6.) * sigma;

    const int cell_count = cell_counts[0] * cell_counts[1] * cell_counts[2];
    // create one empty particle index vector per cell (including the halo cells)
    cells.resize(cell_count);

    // collect the inner cells and halo cells and boundary cells separately to make calculations easier later on
    // (removes some nested loops)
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
                // no else-if: with a single inner layer a cell is on both the lower and the upper boundary
                if (position[axis] == 0) {
                    boundary_cells[axis][0].push_back(cell_index);
                }
                if (position[axis] == cell_counts[axis] - 3) {
                    boundary_cells[axis][1].push_back(cell_index);
                }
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
    // Making a case distinction to remove the old inner loop so vectorizing gets easier
    if (third_dim) {
        std::array<int, 3> cell_position{};
        for (std::size_t i = 0; i < data.p_x.size(); ++i) {
            const int tmp_x = static_cast<int>(std::floor((data.p_x[i] - domain_anchor[0]) / cell_dimensions[0]));
            const int tmp_y = static_cast<int>(std::floor((data.p_y[i] - domain_anchor[1]) / cell_dimensions[1]));
            const int tmp_z = static_cast<int>(std::floor((data.p_z[i] - domain_anchor[2]) / cell_dimensions[2]));
            // clamp to cells that exist so we can at most write in the halo
            cell_position[0] = std::clamp(tmp_x, -1, cell_counts[0] - 2);
            cell_position[1] = std::clamp(tmp_y, -1, cell_counts[1] - 2);
            cell_position[2] = std::clamp(tmp_z, -1, cell_counts[2] - 2);

            cells[cellPositionToIndex(cell_position)].push_back(i);
        }
    }
    else {
        std::array<int, 3> cell_position{};
        for (std::size_t i = 0; i < data.p_x.size(); ++i) {
            const int tmp_x = static_cast<int>(std::floor((data.p_x[i] - domain_anchor[0]) / cell_dimensions[0]));
            const int tmp_y = static_cast<int>(std::floor((data.p_y[i] - domain_anchor[1]) / cell_dimensions[1]));
            // clamp to cells that exist so we can at most write in the halo
            cell_position[0] = std::clamp(tmp_x, -1, cell_counts[0] - 2);
            cell_position[1] = std::clamp(tmp_y, -1, cell_counts[1] - 2);

            cells[cellPositionToIndex(cell_position)].push_back(i);
        }
    }
}

void LinkedCellContainer::updateForce(const forces::PairwiseForce &force) {
    // reset the old force
    resetForces();

    // apply the boundary conditions
    // outflow deletes all halo cells of that face
    // reflection applies forces to keep the cells in the domain so this has to happen here after the forces get reset.
    applyBoundaryConditions(force);

    // sort the particles in their new cells
    sortParticles();

    // compute the force of particles using a forward stencil and newtons third law.
    for (const auto cell : inner_cells) {
        applyForcesInCell(cells[cell], force);
        for (const auto offset : forward_stencil) {
            applyForcesBetweenCells(cells[cell], cells[cell + offset], force);
        }
    }
}

void LinkedCellContainer::applyForcesInCell(const std::vector<size_t> &cell, const forces::PairwiseForce &force) {
    for (size_t i = 0; i < cell.size(); ++i) {
        if (gravity_field) {
            data.f_x[cell[i]] += forces::GravityField::calculateGravity(getConstHandle(cell[i]))[0];
            data.f_y[cell[i]] += forces::GravityField::calculateGravity(getConstHandle(cell[i]))[1];
            data.f_z[cell[i]] += forces::GravityField::calculateGravity(getConstHandle(cell[i]))[2];
        }
        for (size_t j = i + 1; j < cell.size(); ++j) {
            std::array<double, 3> delta_f = force.calculateForce(getConstHandle(cell[i]), getConstHandle(cell[j]));
            data.f_x[cell[i]] += delta_f[0];
            data.f_y[cell[i]] += delta_f[1];
            data.f_z[cell[i]] += delta_f[2];

            data.f_x[cell[j]] -= delta_f[0];
            data.f_y[cell[j]] -= delta_f[1];
            data.f_z[cell[j]] -= delta_f[2];
        }
    }
}

void LinkedCellContainer::applyForcesBetweenCells(const std::vector<size_t> &cell_1, const std::vector<size_t> &cell_2,
                                                  const forces::PairwiseForce &force) {
    for (const size_t i : cell_1) {
        for (const size_t j : cell_2) {
            const std::array<double, 3> delta_f = force.calculateForce(getConstHandle(i), getConstHandle(j));
            data.f_x[i] += delta_f[0];
            data.f_y[i] += delta_f[1];
            data.f_z[i] += delta_f[2];

            data.f_x[j] -= delta_f[0];
            data.f_y[j] -= delta_f[1];
            data.f_z[j] -= delta_f[2];
        }
    }
}

void LinkedCellContainer::applyBoundaryConditions(const forces::PairwiseForce &force) {
    // sort the particles in their cells
    sortParticles();

    std::vector<size_t> to_delete;

    for (size_t axis = 0; axis < 3; ++axis) {
        for (size_t direction = 0; direction < 2; ++direction) {
            if (boundary_conditions[axis][direction] == OUTFLOW) {
                applyOutflow(axis, direction, to_delete);
            } else {
                applyReflection(axis, direction, to_delete, force);
            }
        }
    }

    // delete any particles we need to for example from the outflow
    deleteParticles(to_delete);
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

    //switch statement to handle each axis individually

    switch (axis) {
        case 0:
            for (auto cell_index : boundary_cells[axis][direction]) {
                for (const size_t part : cells[cell_index]) {
                    ParticleHandle particle = getHandle(part);
                    // check if the particle is so close to the boundary there is repulsion otherwise skip
                    if (2 * std::abs(particle.getPX() - wall_coord) <= repulsion_distance) {
                        double ghost_x_coord = particle.getPX();
                        // mirror the particle at the wall
                        ghost_x_coord = 2 * wall_coord - ghost_x_coord;
                        ghost.setPX(ghost_x_coord);
                        ghost.setPY(particle.getPY());
                        ghost.setPZ(particle.getPZ());
                        const auto tmp_forces = force.calculateForce(static_cast<ConstParticleHandle>(particle),
                                                                                     static_cast<ConstParticleHandle>(ghost));
                        data.f_x[part] += tmp_forces[0];
                        data.f_y[part] += tmp_forces[1];
                        data.f_z[part] += tmp_forces[2];
                    }
                }
            }
            break;
        case 1:
            for (auto cell_index : boundary_cells[axis][direction]) {
                for (const size_t part : cells[cell_index]) {
                    ParticleHandle particle = getHandle(part);
                    // check if the particle is so close to the boundary there is repulsion otherwise skip
                    if (2 * std::abs(particle.getPY() - wall_coord) <= repulsion_distance) {
                        double ghost_y_coord = particle.getPY();
                        // mirror the particle at the wall
                        ghost_y_coord = 2 * wall_coord - ghost_y_coord;
                        ghost.setPX(particle.getPX());
                        ghost.setPY(ghost_y_coord);
                        ghost.setPZ(particle.getPZ());
                        const auto tmp_forces = force.calculateForce(static_cast<ConstParticleHandle>(particle),
                                                                                     static_cast<ConstParticleHandle>(ghost));
                        data.f_x[part] += tmp_forces[0];
                        data.f_y[part] += tmp_forces[1];
                        data.f_z[part] += tmp_forces[2];
                    }
                }
            }
            break;
        case 2:
            for (auto cell_index : boundary_cells[axis][direction]) {
                for (const size_t part : cells[cell_index]) {
                    ParticleHandle particle = getHandle(part);
                    // check if the particle is so close to the boundary there is repulsion otherwise skip
                    if (2 * std::abs(particle.getPZ() - wall_coord) <= repulsion_distance) {
                        double ghost_z_coord = particle.getPZ();
                        // mirror the particle at the wall
                        ghost_z_coord = 2 * wall_coord - ghost_z_coord;
                        ghost.setPX(particle.getPX());
                        ghost.setPY(particle.getPY());
                        ghost.setPZ(ghost_z_coord);
                        const auto tmp_forces = force.calculateForce(static_cast<ConstParticleHandle>(particle),
                                                                                     static_cast<ConstParticleHandle>(ghost));
                        data.f_x[part] += tmp_forces[0];
                        data.f_y[part] += tmp_forces[1];
                        data.f_z[part] += tmp_forces[2];
                    }
                }
            }
            break;
        default:
            throw std::logic_error("Where did you get a fourth dimension?");
    }
}
