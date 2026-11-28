#include <gtest/gtest.h>

#include <memory>
#include <sstream>
#include <stdexcept>

#include "Command.h"
#include "Inventory.h"
#include "ProductFactory.h"
#include "StockObserver.h"

namespace {

constexpr int kMilk = 1;   // minimum stock 20
constexpr int kChair = 2;  // minimum stock 5

class CommandTest : public ::testing::Test {
protected:
    void SetUp() override {
        inventory.addProduct(PerishableProductFactory(7).createProduct(kMilk, "Milk", 20));
        inventory.addProduct(StandardProductFactory().createProduct(kChair, "Office chair", 5));
    }

    Inventory inventory;
    CommandHistory history;
};

}  // namespace

// ----- Single commands -----

TEST_F(CommandTest, ReceiveCommandAddsStockAndUndoRemovesIt) {
    ReceiveCommand receive(inventory, kChair, 10, Date(2026, 11, 20));

    receive.execute();
    EXPECT_EQ(inventory.stockOf(kChair), 10);

    receive.undo();
    EXPECT_EQ(inventory.stockOf(kChair), 0);
    EXPECT_TRUE(inventory.batchesOf(kChair).empty());
}

TEST_F(CommandTest, UndoReceiveRemovesOnlyThatBatch) {
    inventory.receive(kChair, 4, Date(2026, 11, 18));
    ReceiveCommand receive(inventory, kChair, 10, Date(2026, 11, 20));
    receive.execute();

    receive.undo();

    ASSERT_EQ(inventory.batchesOf(kChair).size(), 1u);
    EXPECT_EQ(inventory.batchesOf(kChair)[0].received, Date(2026, 11, 18));
}

TEST_F(CommandTest, ShipCommandUndoPutsTheSameBatchesBack) {
    inventory.receive(kMilk, 30, Date(2026, 11, 10), Date(2026, 11, 30));
    inventory.receive(kMilk, 20, Date(2026, 11, 12));
    ShipCommand ship(inventory, kMilk, 40);  // empties the first batch, 10 from the second

    ship.execute();
    EXPECT_EQ(inventory.stockOf(kMilk), 10);
    EXPECT_EQ(ship.taken().size(), 2u);

    ship.undo();
    EXPECT_EQ(inventory.stockOf(kMilk), 50);
    ASSERT_EQ(inventory.batchesOf(kMilk).size(), 2u);
    // Both batches are back with their original dates and amounts
    int fromNov10 = 0;
    int fromNov12 = 0;
    for (const Batch& batch : inventory.batchesOf(kMilk)) {
        if (batch.received == Date(2026, 11, 10)) fromNov10 = batch.quantity;
        if (batch.received == Date(2026, 11, 12)) fromNov12 = batch.quantity;
    }
    EXPECT_EQ(fromNov10, 30);
    EXPECT_EQ(fromNov12, 20);
}

TEST_F(CommandTest, CommandsDescribeThemselves) {
    EXPECT_EQ(ReceiveCommand(inventory, kMilk, 30, Date(2026, 11, 20)).description(),
              "Receive 30 x Milk");
    EXPECT_EQ(ShipCommand(inventory, kChair, 2).description(), "Ship 2 x Office chair");
}

TEST_F(CommandTest, UndoBeforeExecuteIsRejected) {
    ReceiveCommand receive(inventory, kChair, 1, Date(2026, 11, 20));
    ShipCommand ship(inventory, kChair, 1);

    EXPECT_THROW(receive.undo(), std::logic_error);
    EXPECT_THROW(ship.undo(), std::logic_error);
}

// ----- CommandHistory -----

TEST_F(CommandTest, HistoryUndoesInReverseOrder) {
    history.run(std::make_unique<ReceiveCommand>(inventory, kChair, 10, Date(2026, 11, 20)));
    history.run(std::make_unique<ShipCommand>(inventory, kChair, 4));
    EXPECT_EQ(inventory.stockOf(kChair), 6);
    EXPECT_EQ(history.size(), 2u);

    EXPECT_EQ(history.undo(), "Ship 4 x Office chair");
    EXPECT_EQ(inventory.stockOf(kChair), 10);

    EXPECT_EQ(history.undo(), "Receive 10 x Office chair");
    EXPECT_EQ(inventory.stockOf(kChair), 0);
    EXPECT_FALSE(history.canUndo());
}

TEST_F(CommandTest, FailedCommandIsNotStored) {
    history.run(std::make_unique<ReceiveCommand>(inventory, kChair, 3, Date(2026, 11, 20)));

    EXPECT_THROW(history.run(std::make_unique<ShipCommand>(inventory, kChair, 99)),
                 std::runtime_error);

    EXPECT_EQ(history.size(), 1u);  // only the receive
    EXPECT_EQ(inventory.stockOf(kChair), 3);
}

TEST_F(CommandTest, UndoWithEmptyHistoryThrows) {
    EXPECT_FALSE(history.canUndo());
    EXPECT_THROW(history.undo(), std::logic_error);
}

TEST_F(CommandTest, UndoAlsoNotifiesObservers) {
    std::ostringstream output;
    LowStockAlert alert(output);
    inventory.addObserver(alert);

    history.run(std::make_unique<ReceiveCommand>(inventory, kMilk, 25, Date(2026, 11, 20)));
    history.run(std::make_unique<ReceiveCommand>(inventory, kMilk, 10, Date(2026, 11, 21)));
    history.undo();  // back to 25: still above 20, no alert
    EXPECT_EQ(output.str(), "");

    history.undo();  // back to 0
    EXPECT_EQ(output.str(), "OUT OF STOCK: Milk (minimum 20)\n");
}
