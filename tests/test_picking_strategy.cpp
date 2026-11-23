#include <gtest/gtest.h>

#include <vector>

#include "PickingStrategy.h"

namespace {

// Three milk batches: the OLDEST one expires LAST, so FIFO and FEFO disagree.
std::vector<Batch> sampleBatches() {
    return {
        Batch{Date(2026, 11, 10), Date(2026, 11, 30), 30},  // index 0: oldest, expires last
        Batch{Date(2026, 11, 12), Date(2026, 11, 19), 20},  // index 1: expires first
        Batch{Date(2026, 11, 15), Date(2026, 11, 22), 10},  // index 2: newest
    };
}

}  // namespace

TEST(PickingStrategyTest, FifoPicksTheOldestBatch) {
    FifoStrategy fifo;
    EXPECT_EQ(fifo.selectBatch(sampleBatches()), 0u);
}

TEST(PickingStrategyTest, LifoPicksTheNewestBatch) {
    LifoStrategy lifo;
    EXPECT_EQ(lifo.selectBatch(sampleBatches()), 2u);
}

TEST(PickingStrategyTest, FefoPicksTheBatchThatExpiresFirst) {
    FefoStrategy fefo;
    EXPECT_EQ(fefo.selectBatch(sampleBatches()), 1u);
}

TEST(PickingStrategyTest, FefoPutsBatchesWithoutExpiryLast) {
    std::vector<Batch> batches = {
        Batch{Date(2026, 11, 1), std::nullopt, 5},
        Batch{Date(2026, 11, 5), Date(2026, 12, 31), 5},
    };
    FefoStrategy fefo;
    EXPECT_EQ(fefo.selectBatch(batches), 1u);
}

TEST(PickingStrategyTest, FefoUsesTheOldestBatchWhenExpiryIsEqual) {
    std::vector<Batch> batches = {
        Batch{Date(2026, 11, 8), Date(2026, 11, 20), 5},
        Batch{Date(2026, 11, 2), Date(2026, 11, 20), 5},
    };
    FefoStrategy fefo;
    EXPECT_EQ(fefo.selectBatch(batches), 1u);
}

TEST(PickingStrategyTest, EachStrategyHasAName) {
    EXPECT_EQ(FifoStrategy().name(), "FIFO (oldest first)");
    EXPECT_EQ(LifoStrategy().name(), "LIFO (newest first)");
    EXPECT_EQ(FefoStrategy().name(), "FEFO (first expired first)");
}
