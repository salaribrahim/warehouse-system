#include <iostream>
#include <memory>
#include <vector>

#include "Inventory.h"
#include "ProductFactory.h"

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

void ship(Inventory& inventory, int productId, int quantity) {
    std::cout << "\nShipping " << quantity << " x " << inventory.product(productId).name()
              << " using " << inventory.pickingStrategy().name() << ":\n";
    for (const Batch& part : inventory.ship(productId, quantity)) {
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

    // Two milk deliveries: the older one has a later expiry date
    inventory.receive(2, 30, Date(2026, 11, 10), Date(2026, 11, 30));
    inventory.receive(2, 20, Date(2026, 11, 12));  // expires after 7 days

    std::cout << "Milk in stock:\n";
    printBatches(inventory, 2);

    // Strategy: same shipping code, different rule
    ship(inventory, 2, 10);  // default FIFO -> oldest batch
    inventory.setPickingStrategy(std::make_unique<FefoStrategy>());
    ship(inventory, 2, 10);  // FEFO -> batch that expires first

    std::cout << "\nMilk left:\n";
    printBatches(inventory, 2);
    return 0;
}
