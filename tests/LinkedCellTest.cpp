//
// Created by hutj on 01.12.26.
//

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <vector>

#include "ParticleContainer/LinkedCellContainer.h"
#include "SimulationParameters.h"

// Expose the inner parts of the LinkedCellContainer so we can test them
namespace {
class InspectableContainer : public LinkedCellContainer {
   public:
    using LinkedCellContainer::LinkedCellContainer;

    using LinkedCellContainer::boundary_cells;
    using LinkedCellContainer::cell_counts;
    using LinkedCellContainer::cell_dimensions;
    using LinkedCellContainer::cellPositionToIndex;
    using LinkedCellContainer::forward_stencil;
    using LinkedCellContainer::halo_cells;
    using LinkedCellContainer::indexToCellPosition;
    using LinkedCellContainer::inner_cells;
    using LinkedCellContainer::isHaloCell;
    using ParticleContainer::data;
    using ParticleContainer::deleteParticles;
};
}  // namespace

// here we dont test boundary conditions yet so we just need some valid dummy values
constexpr std::array<std::array<BoundaryCondition, 2>, 3> boundary_conditions{
    {{OUTFLOW, OUTFLOW}, {OUTFLOW, OUTFLOW}, {OUTFLOW, OUTFLOW}}};

// Test the conversion from cell position to cell index and back as well as the isHalo Function.
// We select an inner cell, a boundary cell and a halo cell and convert them first from position to index, check if the
// isHalo Function works and then back to a position again to make sure the conversions are inverse of each other.
TEST(LinkedCellTest, cellIndexConversion) {
    const InspectableContainer container_3d({0, 0, 0}, {9, 9, 9}, boundary_conditions, true, 3.0);

    // boundary cell
    EXPECT_EQ(container_3d.cellPositionToIndex({1, 1, 1}), 62);
    EXPECT_EQ(container_3d.indexToCellPosition(62), (std::array<int, 3>{1, 1, 1}));
    EXPECT_FALSE(container_3d.isHaloCell(62));

    // halo cell lower boundary
    EXPECT_EQ(container_3d.cellPositionToIndex({-1, 0, 0}), 30);
    EXPECT_EQ(container_3d.indexToCellPosition(30), (std::array<int, 3>{-1, 0, 0}));
    EXPECT_TRUE(container_3d.isHaloCell(30));

    // halo cell upper boundary
    EXPECT_EQ(container_3d.cellPositionToIndex({3, 3, 3}), 124);
    EXPECT_EQ(container_3d.indexToCellPosition(124), (std::array<int, 3>{3, 3, 3}));
    EXPECT_TRUE(container_3d.isHaloCell(124));

    // inner cell
    EXPECT_EQ(container_3d.cellPositionToIndex({2, 2, 2}), 93);
    EXPECT_EQ(container_3d.indexToCellPosition(93), (std::array<int, 3>{2, 2, 2}));
    EXPECT_FALSE(container_3d.isHaloCell(93));
}

// Test the setup of the LinkedCellContainer in 2d so there will be no halos / boundaries in z.
// In particular this test checks that the domain gets divided correctly into cells, that the forward stencil is built
// correctly and that both inner, boundary and halo cells are assigned against what would be expected.
// Importantly we also check the corner cases so that a corner / edge cell is part of multiple boundaries / halos.
TEST(LinkedCellTest, setup2D) {
    const InspectableContainer container({0, 0, 0}, {9, 6, 1}, boundary_conditions, false, 3.0);

    EXPECT_EQ(container.cell_counts, (std::array<int, 3>{5, 4, 1}));
    EXPECT_EQ(container.forward_stencil, (std::vector<std::size_t>{1, 4, 5, 6}));
    EXPECT_EQ(container.inner_cells, (std::vector<std::size_t>{6, 7, 8, 11, 12, 13}));

    // check that the halo cells are correct
    EXPECT_EQ(container.halo_cells[0][0], (std::vector<std::size_t>{0, 5, 10, 15}));
    EXPECT_EQ(container.halo_cells[0][1], (std::vector<std::size_t>{4, 9, 14, 19}));
    EXPECT_EQ(container.halo_cells[1][0], (std::vector<std::size_t>{0, 1, 2, 3, 4}));
    EXPECT_EQ(container.halo_cells[1][1], (std::vector<std::size_t>{15, 16, 17, 18, 19}));
    EXPECT_TRUE(container.halo_cells[2][0].empty());  // z cant have halo cells because this is 2d
    EXPECT_TRUE(container.halo_cells[2][1].empty());

    // check that the boundary cells are correct
    EXPECT_EQ(container.boundary_cells[0][0], (std::vector<std::size_t>{6, 11}));
    EXPECT_EQ(container.boundary_cells[0][1], (std::vector<std::size_t>{8, 13}));
    EXPECT_EQ(container.boundary_cells[1][0], (std::vector<std::size_t>{6, 7, 8}));
    EXPECT_EQ(container.boundary_cells[1][1], (std::vector<std::size_t>{11, 12, 13}));
    EXPECT_TRUE(container.boundary_cells[2][0].empty());  // z cant have boundary cells because this is 2d
    EXPECT_TRUE(container.boundary_cells[2][1].empty());
}

// Test the setup of the LinkedCellContainer in 3d so there WILL be halos / boundaries in z.
// In particular this test checks that the domain gets divided correctly into cells, that the forward stencil is built
// correctly.
TEST(LinkedCellTest, setup3D) {
    const InspectableContainer container({0, 0, 0}, {6, 6, 6}, boundary_conditions, true, 3.0);

    // cutoff fits twice in the domain and we add one cell above and below for each halo
    EXPECT_EQ(container.cell_counts, (std::array<int, 3>{4, 4, 4}));
    EXPECT_EQ(container.forward_stencil, (std::vector<std::size_t>{1, 3, 4, 5, 11, 12, 13, 15, 16, 17, 19, 20, 21}));
}

// Test that is the cell size gets calculated correctly if the domain is not divisible by the cutoff radius.
// Cell sizes should then be stretched so that the cells are never smaller than the cutoff radius and the cells should
// still cover all of the domain and nothing more.
TEST(LinkedCellTest, cellSizeScaling) {
    constexpr std::array<double, 3> domain{10, 7, 3};
    const InspectableContainer container({0, 0, 0}, domain, boundary_conditions, true, 3.0);

    // const int inner_count = std::max(static_cast<int>(domain_dimensions[i] / r_cutoff), 1);
    // cell_dimensions[i] = domain_dimensions[i] / inner_count;

    EXPECT_DOUBLE_EQ(container.cell_dimensions[0], 10.0 / 3.0);
    EXPECT_DOUBLE_EQ(container.cell_dimensions[1], 3.5);
    EXPECT_DOUBLE_EQ(container.cell_dimensions[2], 3.0);

    // +2 on every dimension that has a halo
    EXPECT_EQ(container.cell_counts, (std::array<int, 3>{3 + 2, 2 + 2, 1 + 2}));

    // the inner cells (without the halos) should still exactly cover the domain
    for (std::size_t axis = 0; axis < 3; ++axis) {
        EXPECT_DOUBLE_EQ((container.cell_counts[axis] - 2) * container.cell_dimensions[axis], domain[axis]);
    }
}

// Test that deletePartilces deletes exactly those particles given to it by the index vector.
// We previously had a bug that when we call erase in any order the vectors would shift to fill the empty space and
// indices of particles that came after the erased one could now point to the wrong particles. This meant we would
// delete particles we didn't actually mean to.
TEST(LinkedCellTest, deleteParticles) {
    InspectableContainer container({0, 0, 0}, {6, 6, 6}, boundary_conditions, true, 3.0);

    // 10 test particles each with their own type so we can tell apart which one was deleted
    for (int i = 0; i < 10; ++i) {
        const double value = i;
        container.emplaceBack({value, value, value}, {value, 0.0, 0.0}, value, i);
    }

    // get an unsorted to_delete vector containing duplicates
    std::vector<std::size_t> to_delete{7, 2, 9, 2, 0, 7};
    container.deleteParticles(to_delete);

    // check that the correct amount of particles was deleted (4)
    ASSERT_EQ(container.size(), 6);
    EXPECT_EQ(container.data.velocities.size(), 6);
    EXPECT_EQ(container.data.forces.size(), 6);
    EXPECT_EQ(container.data.old_forces.size(), 6);
    EXPECT_EQ(container.data.masses.size(), 6);
    EXPECT_EQ(container.data.types.size(), 6);

    // check that exactly those remain that were NOT deleted
    const std::vector<int> expected_types{1, 3, 4, 5, 6, 8};
    for (std::size_t i = 0; i < expected_types.size(); ++i) {
        const auto particle = container.getConstHandle(i);
        const double value = expected_types[i];

        EXPECT_EQ(particle.getType(), expected_types[i]);
        EXPECT_EQ(particle.getX(), (std::array<double, 3>{value, value, value}));
        EXPECT_EQ(particle.getV(), (std::array<double, 3>{value, 0.0, 0.0}));
        EXPECT_EQ(particle.getM(), value);
    }
}
