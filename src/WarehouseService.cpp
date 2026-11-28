#include "WarehouseService.h"

#include <stdexcept>

WarehouseService::WarehouseService(std::ostream& alertOutput) : lowStockAlert_(alertOutput) {
    inventory_.addObserver(lowStockAlert_);
    inventory_.addObserver(changeLog_);
}

// ----- Products -----

std::unique_ptr<ProductFactory> WarehouseService::makeFactory(ProductCategory category,
                                                              const ProductOptions& options) {
    switch (category) {
        case ProductCategory::Standard:
            return std::make_unique<StandardProductFactory>();
        case ProductCategory::Perishable:
            return std::make_unique<PerishableProductFactory>(options.shelfLifeDays);
        case ProductCategory::Fragile:
            return std::make_unique<FragileProductFactory>();
        case ProductCategory::Frozen:
            return std::make_unique<FrozenProductFactory>(options.shelfLifeDays,
                                                          options.storageTemperatureCelsius);
        case ProductCategory::Hazardous:
            return std::make_unique<HazardousProductFactory>(options.hazardClass);
        case ProductCategory::Bulky:
            return std::make_unique<BulkyProductFactory>(options.weightKg);
    }
    throw std::invalid_argument("Unknown product category");
}

int WarehouseService::addProduct(ProductCategory category, const std::string& name, int minStock,
                                 const ProductOptions& options) {
    // Factory Method: the chosen factory decides which Product class is built
    std::unique_ptr<ProductFactory> factory = makeFactory(category, options);
    inventory_.addProduct(factory->createProduct(nextId_, name, minStock));
    return nextId_++;
}

// ----- Stock (through the Command pattern) -----

void WarehouseService::receive(int productId, int quantity, const Date& receivedOn,
                               std::optional<Date> expiry) {
    history_.run(
        std::make_unique<ReceiveCommand>(inventory_, productId, quantity, receivedOn, expiry));
}

std::vector<Batch> WarehouseService::ship(int productId, int quantity) {
    auto command = std::make_unique<ShipCommand>(inventory_, productId, quantity);
    ShipCommand& shipment = *command;  // still valid after the history takes ownership
    history_.run(std::move(command));
    return shipment.taken();
}

std::string WarehouseService::undo() {
    return history_.undo();
}

// ----- Picking rule (Strategy pattern) -----

void WarehouseService::setPickingRule(PickingRule rule) {
    switch (rule) {
        case PickingRule::Fifo:
            inventory_.setPickingStrategy(std::make_unique<FifoStrategy>());
            return;
        case PickingRule::Lifo:
            inventory_.setPickingStrategy(std::make_unique<LifoStrategy>());
            return;
        case PickingRule::Fefo:
            inventory_.setPickingStrategy(std::make_unique<FefoStrategy>());
            return;
    }
}

// ----- Demo data -----

void WarehouseService::loadSampleData(const Date& today) {
    if (!inventory_.products().empty()) {
        throw std::logic_error("Sample data can only be loaded into an empty warehouse");
    }

    ProductOptions milk;
    milk.shelfLifeDays = 7;
    ProductOptions yogurt;
    yogurt.shelfLifeDays = 14;
    ProductOptions peas;
    peas.shelfLifeDays = 90;
    ProductOptions iceCream;
    iceCream.shelfLifeDays = 60;
    iceCream.storageTemperatureCelsius = -20;
    ProductOptions thinner;
    thinner.hazardClass = "Flammable";
    ProductOptions batteries;
    batteries.hazardClass = "Lithium batteries";
    ProductOptions washer;
    washer.weightKg = 70;
    ProductOptions sofa;
    sofa.weightKg = 45;

    const int chair = addProduct(ProductCategory::Standard, "Office chair", 5);
    const int lamp = addProduct(ProductCategory::Standard, "Desk lamp", 8);
    const int milkId = addProduct(ProductCategory::Perishable, "Milk", 20, milk);
    const int yogurtId = addProduct(ProductCategory::Perishable, "Yogurt", 15, yogurt);
    const int cups = addProduct(ProductCategory::Fragile, "Glass cups", 10);
    const int vase = addProduct(ProductCategory::Fragile, "Ceramic vase", 3);
    const int peasId = addProduct(ProductCategory::Frozen, "Frozen peas", 15, peas);
    const int iceId = addProduct(ProductCategory::Frozen, "Ice cream", 10, iceCream);
    const int thinnerId = addProduct(ProductCategory::Hazardous, "Paint thinner", 4, thinner);
    const int batteriesId =
        addProduct(ProductCategory::Hazardous, "Power bank", 6, batteries);
    const int washerId = addProduct(ProductCategory::Bulky, "Washing machine", 2, washer);
    const int sofaId = addProduct(ProductCategory::Bulky, "Sofa", 1, sofa);

    // Stock is added directly to the inventory, so loading is not part of the undo history
    inventory_.receive(chair, 12, today.addDays(-20));
    inventory_.receive(lamp, 15, today.addDays(-12));
    // Two milk deliveries: the older one expires later, so FIFO and FEFO disagree
    inventory_.receive(milkId, 30, today.addDays(-6), today.addDays(20));
    inventory_.receive(milkId, 20, today.addDays(-2));
    inventory_.receive(yogurtId, 25, today.addDays(-3));
    inventory_.receive(cups, 40, today.addDays(-15));
    inventory_.receive(vase, 6, today.addDays(-30));
    inventory_.receive(peasId, 35, today.addDays(-10));
    inventory_.receive(iceId, 18, today.addDays(-4));
    inventory_.receive(thinnerId, 9, today.addDays(-25));
    inventory_.receive(batteriesId, 14, today.addDays(-8));
    inventory_.receive(washerId, 4, today.addDays(-14));
    inventory_.receive(sofaId, 2, today.addDays(-5));
}
