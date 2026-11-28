#pragma once
#include <memory>
#include <optional>
#include <ostream>
#include <string>
#include <vector>

#include "Batch.h"
#include "Command.h"
#include "Date.h"
#include "Inventory.h"
#include "ProductFactory.h"
#include "StockObserver.h"

// The six kinds of products the warehouse can store
enum class ProductCategory { Standard, Perishable, Fragile, Frozen, Hazardous, Bulky };

// The three picking rules (see PickingStrategy.h)
enum class PickingRule { Fifo, Lifo, Fefo };

// Extra details that only some categories need
struct ProductOptions {
    int shelfLifeDays = 0;                // Perishable, Frozen
    int storageTemperatureCelsius = -18;  // Frozen
    std::string hazardClass;              // Hazardous
    double weightKg = 0.0;                // Bulky
};

// ============================================================
//  FACADE pattern (GoF, structural)
//
//  The warehouse is made of many parts: factories, the inventory,
//  picking strategies, observers and the command history.
//  WarehouseService puts one simple interface in front of all of
//  them, so the user interface only has to talk to this class.
// ============================================================
class WarehouseService {
public:
    // Low-stock warnings are written to the given output
    explicit WarehouseService(std::ostream& alertOutput);

    // Creates a product with the right factory and returns its new id
    int addProduct(ProductCategory category, const std::string& name, int minStock,
                   const ProductOptions& options = {});

    // Stock changes go through commands, so they can be undone
    void receive(int productId, int quantity, const Date& receivedOn,
                 std::optional<Date> expiry = std::nullopt);
    std::vector<Batch> ship(int productId, int quantity);

    bool canUndo() const { return history_.canUndo(); }
    std::string undo();  // returns what was undone, e.g. "Ship 5 x Milk"

    void setPickingRule(PickingRule rule);
    std::string pickingRuleName() const { return inventory_.pickingStrategy().name(); }

    // Fills an empty warehouse with realistic demo products and stock
    void loadSampleData(const Date& today);

    // Read-only access for showing the stock on screen
    const Inventory& inventory() const { return inventory_; }
    const std::vector<std::string>& changeLog() const { return changeLog_.entries(); }

private:
    static std::unique_ptr<ProductFactory> makeFactory(ProductCategory category,
                                                       const ProductOptions& options);

    // Order matters: observers must exist before (and be destroyed after) the
    // inventory that points to them, and the history refers to the inventory.
    LowStockAlert lowStockAlert_;
    StockChangeLog changeLog_;
    Inventory inventory_;
    CommandHistory history_;
    int nextId_ = 1;
};
