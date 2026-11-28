#include <gtest/gtest.h>

#include <sstream>
#include <stdexcept>
#include <string>

#include "WarehouseService.h"

namespace {

class WarehouseServiceTest : public ::testing::Test {
protected:
    std::ostringstream alerts;
    WarehouseService service{alerts};
};

ProductOptions shelfLife(int days) {
    ProductOptions options;
    options.shelfLifeDays = days;
    return options;
}

}  // namespace

TEST_F(WarehouseServiceTest, AddProductGivesNewIdsAndTheRightType) {
    const int chair = service.addProduct(ProductCategory::Standard, "Office chair", 5);
    const int milk = service.addProduct(ProductCategory::Perishable, "Milk", 20, shelfLife(7));

    EXPECT_EQ(chair, 1);
    EXPECT_EQ(milk, 2);
    EXPECT_EQ(service.inventory().product(chair).type(), "Standard");
    EXPECT_EQ(service.inventory().product(milk).type(), "Perishable");
}

TEST_F(WarehouseServiceTest, EveryCategoryCanBeCreated) {
    ProductOptions frozen = shelfLife(90);
    ProductOptions hazardous;
    hazardous.hazardClass = "Flammable";
    ProductOptions bulky;
    bulky.weightKg = 50;

    EXPECT_EQ(service.inventory().product(service.addProduct(ProductCategory::Fragile, "Cups", 1))
                  .type(),
              "Fragile");
    EXPECT_EQ(service.inventory()
                  .product(service.addProduct(ProductCategory::Frozen, "Peas", 1, frozen))
                  .type(),
              "Frozen");
    EXPECT_EQ(service.inventory()
                  .product(service.addProduct(ProductCategory::Hazardous, "Thinner", 1, hazardous))
                  .type(),
              "Hazardous");
    EXPECT_EQ(service.inventory()
                  .product(service.addProduct(ProductCategory::Bulky, "Sofa", 1, bulky))
                  .type(),
              "Bulky");
}

TEST_F(WarehouseServiceTest, MissingCategoryDetailsAreRejected) {
    // A perishable product needs a shelf life
    EXPECT_THROW(service.addProduct(ProductCategory::Perishable, "Milk", 5), std::invalid_argument);
    EXPECT_TRUE(service.inventory().products().empty());
}

TEST_F(WarehouseServiceTest, ReceiveShipAndUndoWorkTogether) {
    const int chair = service.addProduct(ProductCategory::Standard, "Office chair", 2);

    service.receive(chair, 10, Date(2026, 11, 20));
    service.ship(chair, 4);
    EXPECT_EQ(service.inventory().stockOf(chair), 6);

    EXPECT_TRUE(service.canUndo());
    EXPECT_EQ(service.undo(), "Ship 4 x Office chair");
    EXPECT_EQ(service.inventory().stockOf(chair), 10);
}

TEST_F(WarehouseServiceTest, PickingRuleCanBeChanged) {
    EXPECT_EQ(service.pickingRuleName(), "FIFO (oldest first)");
    service.setPickingRule(PickingRule::Fefo);
    EXPECT_EQ(service.pickingRuleName(), "FEFO (first expired first)");
    service.setPickingRule(PickingRule::Lifo);
    EXPECT_EQ(service.pickingRuleName(), "LIFO (newest first)");
}

TEST_F(WarehouseServiceTest, AlertsAndChangeLogAreConnected) {
    const int milk = service.addProduct(ProductCategory::Perishable, "Milk", 20, shelfLife(7));

    service.receive(milk, 25, Date(2026, 11, 20));
    service.ship(milk, 10);

    EXPECT_EQ(alerts.str(), "LOW STOCK: Milk has 15 left (minimum 20)\n");
    EXPECT_EQ(service.changeLog().size(), 2u);
}

TEST_F(WarehouseServiceTest, SampleDataFillsAnEmptyWarehouseOnlyOnce) {
    service.loadSampleData(Date(2026, 11, 28));

    EXPECT_EQ(service.inventory().products().size(), 12u);
    EXPECT_EQ(service.inventory().stockOf(3), 50);  // milk: 30 + 20
    EXPECT_FALSE(service.canUndo());                // loading is not an undoable action
    EXPECT_EQ(alerts.str(), "");                    // everything starts above its minimum
    EXPECT_THROW(service.loadSampleData(Date(2026, 11, 28)), std::logic_error);
}

TEST_F(WarehouseServiceTest, SampleMilkShowsTheDifferenceBetweenFifoAndFefo) {
    service.loadSampleData(Date(2026, 11, 28));

    auto fifo = service.ship(3, 1);
    service.setPickingRule(PickingRule::Fefo);
    auto fefo = service.ship(3, 1);

    EXPECT_EQ(fifo[0].received, Date(2026, 11, 22));  // the older delivery
    EXPECT_EQ(fefo[0].received, Date(2026, 11, 26));  // the one that expires first
}
