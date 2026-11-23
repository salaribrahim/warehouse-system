#include <gtest/gtest.h>

#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "Inventory.h"
#include "ProductFactory.h"
#include "StockObserver.h"

namespace {

constexpr int kMilk = 1;  // minimum stock 20

// A fake observer that only remembers what it was told
class RecordingObserver : public StockObserver {
public:
    void onStockChanged(const Product& product, int newQuantity) override {
        calls.push_back(product.name() + "=" + std::to_string(newQuantity));
    }
    std::vector<std::string> calls;
};

class StockObserverTest : public ::testing::Test {
protected:
    void SetUp() override {
        inventory.addProduct(PerishableProductFactory(7).createProduct(kMilk, "Milk", 20));
    }

    Inventory inventory;
};

}  // namespace

// ----- The Inventory notifies its observers -----

TEST_F(StockObserverTest, ObserverIsNotifiedOnReceiveAndShip) {
    RecordingObserver observer;
    inventory.addObserver(observer);

    inventory.receive(kMilk, 50, Date(2026, 11, 20));
    inventory.ship(kMilk, 15);

    EXPECT_EQ(observer.calls, (std::vector<std::string>{"Milk=50", "Milk=35"}));
}

TEST_F(StockObserverTest, AllObserversAreNotified) {
    RecordingObserver first;
    RecordingObserver second;
    inventory.addObserver(first);
    inventory.addObserver(second);

    inventory.receive(kMilk, 10, Date(2026, 11, 20));

    EXPECT_EQ(first.calls.size(), 1u);
    EXPECT_EQ(second.calls.size(), 1u);
}

TEST_F(StockObserverTest, AddingTheSameObserverTwiceNotifiesItOnce) {
    RecordingObserver observer;
    inventory.addObserver(observer);
    inventory.addObserver(observer);

    inventory.receive(kMilk, 10, Date(2026, 11, 20));

    EXPECT_EQ(observer.calls.size(), 1u);
}

TEST_F(StockObserverTest, RemovedObserverIsNotNotified) {
    RecordingObserver observer;
    inventory.addObserver(observer);
    inventory.removeObserver(observer);

    inventory.receive(kMilk, 10, Date(2026, 11, 20));

    EXPECT_TRUE(observer.calls.empty());
}

TEST_F(StockObserverTest, FailedShipmentDoesNotNotify) {
    inventory.receive(kMilk, 5, Date(2026, 11, 20));
    RecordingObserver observer;
    inventory.addObserver(observer);

    EXPECT_THROW(inventory.ship(kMilk, 10), std::runtime_error);
    EXPECT_TRUE(observer.calls.empty());
}

// ----- LowStockAlert -----

TEST_F(StockObserverTest, LowStockAlertWarnsBelowMinimum) {
    std::ostringstream output;
    LowStockAlert alert(output);
    inventory.addObserver(alert);

    inventory.receive(kMilk, 25, Date(2026, 11, 20));  // 25 >= 20: no warning
    EXPECT_EQ(output.str(), "");

    inventory.ship(kMilk, 10);  // 15 < 20: warning
    EXPECT_EQ(output.str(), "LOW STOCK: Milk has 15 left (minimum 20)\n");
}

TEST_F(StockObserverTest, LowStockAlertReportsOutOfStock) {
    std::ostringstream output;
    LowStockAlert alert(output);
    inventory.receive(kMilk, 5, Date(2026, 11, 20));
    inventory.addObserver(alert);

    inventory.ship(kMilk, 5);

    EXPECT_EQ(output.str(), "OUT OF STOCK: Milk (minimum 20)\n");
}

// ----- StockChangeLog -----

TEST_F(StockObserverTest, StockChangeLogRecordsEveryChange) {
    StockChangeLog log;
    inventory.addObserver(log);

    inventory.receive(kMilk, 30, Date(2026, 11, 20));
    inventory.ship(kMilk, 12);

    EXPECT_EQ(log.entries(), (std::vector<std::string>{"Milk: stock is now 30",
                                                       "Milk: stock is now 18"}));
}
