/**
 * @file WarehouseService.h
 * @brief Facade pattern: one simple interface to the whole warehouse.
 */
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

/// @brief The six kinds of products the warehouse can store.
enum class ProductCategory { Standard, Perishable, Fragile, Frozen, Hazardous, Bulky };

/// @brief The three picking rules (see PickingStrategy).
enum class PickingRule { Fifo, Lifo, Fefo };

/// @brief Extra details that only some categories need.
struct ProductOptions {
    int shelfLifeDays = 0;                ///< Perishable and Frozen
    int storageTemperatureCelsius = -18;  ///< Frozen
    std::string hazardClass;              ///< Hazardous
    double weightKg = 0.0;                ///< Bulky
};

/**
 * @brief The **Facade** pattern (GoF, structural).
 *
 * The warehouse is made of many parts: the product factories, the Inventory,
 * the picking strategies, the observers and the command history.
 * WarehouseService puts one simple interface in front of all of them, so the
 * user interface (ConsoleMenu) only has to talk to this class
 * (principle of least knowledge).
 */
class WarehouseService {
public:
    /// @param alertOutput Where low-stock warnings are written, e.g. std::cout
    explicit WarehouseService(std::ostream& alertOutput);

    /**
     * @brief Creates a product with the matching factory (Factory Method).
     * @return The new product's id (1, 2, 3, ...)
     * @throws std::invalid_argument if the product data is invalid,
     *         e.g. a perishable product without a shelf life
     */
    int addProduct(ProductCategory category, const std::string& name, int minStock,
                   const ProductOptions& options = {});

    /// @brief Receives stock through a ReceiveCommand, so it can be undone.
    void receive(int productId, int quantity, const Date& receivedOn,
                 std::optional<Date> expiry = std::nullopt);
    /**
     * @brief Ships stock through a ShipCommand, so it can be undone.
     * @return How much was taken from each batch
     */
    std::vector<Batch> ship(int productId, int quantity);

    bool canUndo() const { return history_.canUndo(); }  ///< True if there is something to undo
    /**
     * @brief Undoes the last receive or shipment.
     * @return What was undone, e.g. "Ship 5 x Milk"
     * @throws std::logic_error if there is nothing to undo
     */
    std::string undo();

    /// @brief Switches the picking strategy (Strategy pattern).
    void setPickingRule(PickingRule rule);
    /// @brief Name of the current picking rule.
    std::string pickingRuleName() const { return inventory_.pickingStrategy().name(); }

    /**
     * @brief Fills an empty warehouse with 12 realistic demo products and stock.
     * @throws std::logic_error if the warehouse already has products
     */
    void loadSampleData(const Date& today);

    /// @brief Read-only access, for showing the stock on screen.
    const Inventory& inventory() const { return inventory_; }
    /// @brief History of stock changes recorded by the StockChangeLog observer.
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
