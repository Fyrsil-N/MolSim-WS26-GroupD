//
// Created by hutj on 02.11.26.
//

#include <gtest/gtest.h>

#include <array>
#include <cstddef>

#include "ParticleContainer/DirectSumContainer.h"
#include "ParticleContainer/utils/ConstParticleHandle.h"
#include "TestHelpers.h"
#include "forces/PairwiseForce.h"

using testHelpers::CallCountingForce;

namespace {
// Expose the memory address of the data so that we can check for relocations later on
class InspectableContainer : public DirectSumContainer {
   public:
    const void *positionXAddress() const { return data.position_x.data(); }
    const void *positionYAddress() const { return data.position_y.data(); }
    const void *positionZAddress() const { return data.position_z.data(); }
};

class DirectSumTest : public testing::Test {
   protected:
    InspectableContainer container;

    DirectSumTest() {
        // fill the container with 10 particles indexed using their type
        for (int i = 0; i < 10; i++) {
            container.emplaceBack({0.0, 0.0, 0.0}, {0.0, 0.0, 0.0}, 1.0, i);
        }
    }
};

// Force that is different for every pair, so that a missing or duplicated pair changes the result
class UniquePairsForce : public forces::PairwiseForce {
   public:
    std::array<double, 3> calculateForce(const ConstParticleHandle p1, const ConstParticleHandle p2) const override {
        const double value = (p1.getType() + 1.0) * (p2.getType() + 1.0);
        return {-value, value, 2 * value};
    }
};
}  // namespace

// Test Constructing a ParticleContainer and filling it with emplace back.
TEST_F(DirectSumTest, constructor) {
    ASSERT_EQ(container.size(), 10);

    for (std::size_t i = 0; i < 10; i++) {
        EXPECT_EQ(container.getConstHandle(i).getType(), i);
    }
}

// Test that filling a particle container after specifying the required size with reserve does not need to copy or
// relocate anything.
TEST_F(DirectSumTest, reserve) {
    ASSERT_EQ(container.size(), 10);

    // reserve space for 10 additional particles
    container.reserve(container.size() + 10);

    const std::array<const void *, 3> positions_address = {container.positionXAddress(), container.positionYAddress(),
                                                           container.positionZAddress()};

    // fill the container with 10 particles indexed using their type
    for (int i = 10; i < 20; i++) {
        container.emplaceBack({0.0, 0.0, 0.0}, {0.0, 0.0, 0.0}, 1.0, i);
    }

    ASSERT_EQ(container.size(), 20);
    // make sure the data (and by extension all particles) has not moved
    ASSERT_EQ(positions_address[0], container.positionXAddress());
    ASSERT_EQ(positions_address[1], container.positionYAddress());
    ASSERT_EQ(positions_address[2], container.positionZAddress());

    for (std::size_t i = 0; i < 20; i++) {
        EXPECT_EQ(container.getConstHandle(i).getType(), i);
    }
}

// Test that DirectSumContainer::updateForce actually goes over each unique pair exactly once
TEST_F(DirectSumTest, updateForce) {
    CallCountingForce force;
    std::unique_ptr<forces::GravityField> field = std::make_unique<forces::GravityField>(0);

    // compute the number of unique pairs
    std::size_t expected_number_of_pairs = container.size() * (container.size() - 1) / 2;

    container.updateForce(force, *field);

    ASSERT_EQ(force.function_calls, expected_number_of_pairs);
    ASSERT_EQ(force.pairs.size(), expected_number_of_pairs);
}

// Test that updateForce correctly adds the force to one and subtracts it from the other particle (newton's third law)
TEST(DirectSumForceTest, updateForceAccumulatesForces) {
    const UniquePairsForce pair_force;

    std::unique_ptr<forces::GravityField> field = std::make_unique<forces::GravityField>(0);

    // pair (0, 1) -> 2, pair (0, 2) -> 3, pair (1, 2) -> 6
    constexpr std::array<double, 3> expected = {2.0 + 3.0, -2.0 + 6.0, -3.0 - 6.0};

    DirectSumContainer container;
    for (int i = 0; i < 3; i++) {
        container.emplaceBack({0.0, 0.0, 0.0}, {0.0, 0.0, 0.0}, 1.0, i);
    }

    container.updateForce(pair_force, *field);

    std::size_t index = 0;
    for (const auto &p : container) {
        const auto f = p.getF();
        EXPECT_DOUBLE_EQ(f[0], -expected.at(index));
        EXPECT_DOUBLE_EQ(f[1], expected.at(index));
        EXPECT_DOUBLE_EQ(f[2], 2 * expected.at(index));
        ++index;
    }
}
