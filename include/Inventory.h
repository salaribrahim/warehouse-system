#pragma once
#include <map>
#include <memory>
#include <optional>
#include <vector>

#include "Batch.h"
#include "PickingStrategy.h"
#include "Product.h"
#include "StockObserver.h"

// Keeps all products and their stock batches.
// Shipping uses a PickingStrategy (FIFO by default) that can be changed at runtime.
// Observers are told about every stock change (Observer pattern).
class Inventory {
public:
    Inventory();

    // ----- Products -----
    void addProduct(std::unique_ptr<Product> product);  // id must be unique
    bool hasProduct(int productId) const;
    const Product& product(int productId) const;        // throws std::out_of_range
    std::vector<const Product*> products() const;       // sorted by id

    // ----- Stock -----
    // Adds a new batch. Perishable products get an expiry date automatically
    // (received date + shelf life) unless one is given.
    Batch receive(int productId, int quantity, const Date& receivedOn,
                  std::optional<Date> expiry = std::nullopt);

    // Takes items out using the current picking strategy.
    // Returns how much was taken from each batch.
    // Throws std::runtime_error (and changes nothing) if there is not enough stock.
    std::vector<Batch> ship(int productId, int quantity);

    // Reverse operations, used by the Command pattern for undo:
    // removeBatch takes away one exact batch that was received earlier,
    // restoreBatches puts shipped quantities back into their batches.
    void removeBatch(int productId, const Batch& batch);
    void restoreBatches(int productId, const std::vector<Batch>& parts);

    int stockOf(int productId) const;
    const std::vector<Batch>& batchesOf(int productId) const;

    // ----- Strategy -----
    void setPickingStrategy(std::unique_ptr<PickingStrategy> strategy);
    const PickingStrategy& pickingStrategy() const { return *strategy_; }

    // ----- Observers -----
    // The Inventory does not own the observers: they must live longer than it,
    // or be removed before they are destroyed.
    void addObserver(StockObserver& observer);
    void removeObserver(StockObserver& observer);

private:
    struct Entry {
        std::unique_ptr<Product> product;
        std::vector<Batch> batches;
    };

    Entry& entry(int productId);
    const Entry& entry(int productId) const;
    void notifyObservers(int productId) const;

    std::map<int, Entry> entries_;
    std::unique_ptr<PickingStrategy> strategy_;
    std::vector<StockObserver*> observers_;
};
