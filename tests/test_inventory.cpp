#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>

#include "Inventory.h"
#include "ProductFactory.h"

namespace {

constexpr int kChair = 1;
constexpr int kMilk = 2;

// A small warehouse used by most tests: a chair and milk (7 days shelf life)
class InventoryTest : public ::testing::Test {
protected:
    void SetUp() override {
        inventory.addProduct(StandardProductFactory().createProduct(kChair, "Office chair", 5));
        inventory.addProduct(PerishableProductFactory(7).createProduct(kMilk, "Milk", 20));
    }

    Inventory inventory;
};

}  // namespace

// ----- Products -----

TEST_F(InventoryTest, FindsAddedProducts) {
    EXPECT_TRUE(inventory.hasProduct(kChair));
    EXPECT_EQ(inventory.product(kMilk).name(), "Milk");
    EXPECT_EQ(inventory.products().size(), 2u);
    EXPECT_EQ(inventory.stockOf(kChair), 0);
}

TEST_F(InventoryTest, RejectsDuplicateProductId) {
    EXPECT_THROW(inventory.addProduct(StandardProductFactory().createProduct(kChair, "Desk", 1)),
                 std::invalid_argument);
}

TEST_F(InventoryTest, UnknownProductThrows) {
    EXPECT_THROW(inventory.stockOf(99), std::out_of_range);
    EXPECT_THROW(inventory.receive(99, 5, Date(2026, 11, 23)), std::out_of_range);
}

// ----- Receiving -----

TEST_F(InventoryTest, ReceivingIncreasesStock) {
    inventory.receive(kChair, 10, Date(2026, 11, 20));
    inventory.receive(kChair, 5, Date(2026, 11, 21));

    EXPECT_EQ(inventory.stockOf(kChair), 15);
    EXPECT_EQ(inventory.batchesOf(kChair).size(), 2u);
}

TEST_F(InventoryTest, PerishableBatchGetsExpiryFromShelfLife) {
    Batch batch = inventory.receive(kMilk, 30, Date(2026, 11, 20));

    ASSERT_TRUE(batch.expiry.has_value());
    EXPECT_EQ(*batch.expiry, Date(2026, 11, 27));  // 20 + 7 days
}

TEST_F(InventoryTest, StandardBatchHasNoExpiry) {
    Batch batch = inventory.receive(kChair, 3, Date(2026, 11, 20));
    EXPECT_FALSE(batch.expiry.has_value());
}

TEST_F(InventoryTest, PrintedExpiryDateIsUsedWhenGiven) {
    Batch batch = inventory.receive(kMilk, 10, Date(2026, 11, 20), Date(2026, 12, 5));
    EXPECT_EQ(*batch.expiry, Date(2026, 12, 5));
}

TEST_F(InventoryTest, RejectsInvalidReceiving) {
    EXPECT_THROW(inventory.receive(kChair, 0, Date(2026, 11, 20)), std::invalid_argument);
    // A chair cannot have an expiry date
    EXPECT_THROW(inventory.receive(kChair, 5, Date(2026, 11, 20), Date(2026, 12, 1)),
                 std::invalid_argument);
    // Expiry before the delivery date makes no sense
    EXPECT_THROW(inventory.receive(kMilk, 5, Date(2026, 11, 20), Date(2026, 11, 19)),
                 std::invalid_argument);
}

// ----- Shipping -----

TEST_F(InventoryTest, ShippingWithFifoUsesOldestBatchesFirst) {
    inventory.receive(kChair, 30, Date(2026, 11, 10));
    inventory.receive(kChair, 20, Date(2026, 11, 12));

    auto taken = inventory.ship(kChair, 40);  // all 30 from the first, 10 from the second

    ASSERT_EQ(taken.size(), 2u);
    EXPECT_EQ(taken[0].received, Date(2026, 11, 10));
    EXPECT_EQ(taken[0].quantity, 30);
    EXPECT_EQ(taken[1].received, Date(2026, 11, 12));
    EXPECT_EQ(taken[1].quantity, 10);

    EXPECT_EQ(inventory.stockOf(kChair), 10);
    ASSERT_EQ(inventory.batchesOf(kChair).size(), 1u);  // the empty batch is removed
    EXPECT_EQ(inventory.batchesOf(kChair)[0].received, Date(2026, 11, 12));
}

TEST_F(InventoryTest, ShippingWithFefoUsesSoonestExpiringBatchFirst) {
    inventory.receive(kMilk, 30, Date(2026, 11, 10), Date(2026, 11, 30));  // expires last
    inventory.receive(kMilk, 20, Date(2026, 11, 12));                      // expires 11-19

    inventory.setPickingStrategy(std::make_unique<FefoStrategy>());
    auto taken = inventory.ship(kMilk, 5);

    ASSERT_EQ(taken.size(), 1u);
    EXPECT_EQ(*taken[0].expiry, Date(2026, 11, 19));
}

TEST_F(InventoryTest, StrategyCanBeSwitchedAtRuntime) {
    inventory.receive(kMilk, 30, Date(2026, 11, 10), Date(2026, 11, 30));
    inventory.receive(kMilk, 20, Date(2026, 11, 12));

    EXPECT_EQ(inventory.ship(kMilk, 1)[0].received, Date(2026, 11, 10));  // FIFO (default)

    inventory.setPickingStrategy(std::make_unique<FefoStrategy>());
    EXPECT_EQ(inventory.ship(kMilk, 1)[0].received, Date(2026, 11, 12));  // now FEFO

    EXPECT_EQ(inventory.pickingStrategy().name(), "FEFO (first expired first)");
}

TEST_F(InventoryTest, ShippingTooMuchThrowsAndChangesNothing) {
    inventory.receive(kChair, 10, Date(2026, 11, 20));

    EXPECT_THROW(inventory.ship(kChair, 11), std::runtime_error);
    EXPECT_EQ(inventory.stockOf(kChair), 10);
}

TEST_F(InventoryTest, RejectsNonPositiveShipQuantityAndEmptyStrategy) {
    EXPECT_THROW(inventory.ship(kChair, 0), std::invalid_argument);
    EXPECT_THROW(inventory.setPickingStrategy(nullptr), std::invalid_argument);
}
