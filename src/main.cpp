#include <iostream>
#include <memory>
#include <vector>

#include "Command.h"
#include "Inventory.h"
#include "ProductFactory.h"
#include "StockObserver.h"

namespace {

void printBatches(const Inventory& inventory, int productId) {
    for (const Batch& batch : inventory.batchesOf(productId)) {
        std::cout << "    received " << batch.received.toString();
        if (batch.expiry) {
            std::cout << ", expires " << batch.expiry->toString();
        }
        std::cout << ", qty " << batch.quantity << "\n";
    }
}

void ship(Inventory& inventory, CommandHistory& history, int productId, int quantity) {
    std::cout << "\nShipping " << quantity << " x " << inventory.product(productId).name()
              << " using " << inventory.pickingStrategy().name() << ":\n";
    auto command = std::make_unique<ShipCommand>(inventory, productId, quantity);
    ShipCommand& shipment = *command;
    history.run(std::move(command));  // Command: executed and remembered for undo
    for (const Batch& part : shipment.taken()) {
        std::cout << "    took " << part.quantity << " from batch received "
                  << part.received.toString() << "\n";
    }
}

}  // namespace

int main() {
    std::cout << "====== WAREHOUSE SYSTEM ======\n\n";

    // Factory Method: each factory builds one kind of product
    Inventory inventory;
    inventory.addProduct(StandardProductFactory().createProduct(1, "Office chair", 5));
    inventory.addProduct(PerishableProductFactory(7).createProduct(2, "Milk", 20));
    inventory.addProduct(FragileProductFactory().createProduct(3, "Glass cups", 10));
    inventory.addProduct(FrozenProductFactory(90).createProduct(4, "Frozen peas", 15));
    inventory.addProduct(HazardousProductFactory("Flammable").createProduct(5, "Paint thinner", 4));
    inventory.addProduct(BulkyProductFactory(70).createProduct(6, "Washing machine", 2));

    std::cout << "Products:\n";
    for (const Product* product : inventory.products()) {
        std::cout << "  #" << product->id() << "  " << product->name() << "  ["
                  << product->type() << "]\n"
                  << "      " << product->handlingInstructions() << "\n";
    }
    std::cout << "\n";

    // Observer: get a warning whenever a product runs low
    LowStockAlert lowStockAlert(std::cout);
    inventory.addObserver(lowStockAlert);

    // Two milk deliveries: the older one has a later expiry date
    CommandHistory history;
    history.run(std::make_unique<ReceiveCommand>(inventory, 2, 30, Date(2026, 11, 10),
                                                 Date(2026, 11, 30)));
    history.run(std::make_unique<ReceiveCommand>(inventory, 2, 20, Date(2026, 11, 12)));

    std::cout << "Milk in stock:\n";
    printBatches(inventory, 2);

    // Strategy: same shipping code, different rule
    ship(inventory, history, 2, 10);  // default FIFO -> oldest batch
    inventory.setPickingStrategy(std::make_unique<FefoStrategy>());
    ship(inventory, history, 2, 10);  // FEFO -> batch that expires first
    ship(inventory, history, 2, 15);  // milk drops below its minimum of 20 -> alert

    std::cout << "\nMilk left:\n";
    printBatches(inventory, 2);

    // Command: undo the last shipment
    std::cout << "\nUndo: " << history.undo() << "\n";
    std::cout << "Milk after undo:\n";
    printBatches(inventory, 2);
    return 0;
}
