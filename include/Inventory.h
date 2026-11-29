/**
 * @file Inventory.h
 * @brief The warehouse stock: products and their batches.
 */
#pragma once
#include <map>
#include <memory>
#include <optional>
#include <vector>

#include "Batch.h"
#include "PickingStrategy.h"
#include "Product.h"
#include "StockObserver.h"

/**
 * @brief Keeps all products and their stock batches.
 *
 * - Shipping asks a PickingStrategy which batch to use (Strategy pattern,
 *   FIFO by default, changeable at runtime).
 * - Every stock change is announced to the subscribed StockObserver objects
 *   (Observer pattern; the Inventory is the subject).
 * - removeBatch() and restoreBatches() reverse a receive or a shipment,
 *   which the Command pattern uses for undo.
 */
class Inventory {
public:
    /// @brief Creates an empty inventory that picks with FIFO.
    Inventory();

    /// @name Products
    /// @{

    /**
     * @brief Adds a product.
     * @throws std::invalid_argument if the product is empty or its id is already used
     */
    void addProduct(std::unique_ptr<Product> product);
    /// @brief True if a product with this id exists.
    bool hasProduct(int productId) const;
    /// @throws std::out_of_range if there is no such product
    const Product& product(int productId) const;
    /// @brief All products, sorted by id.
    std::vector<const Product*> products() const;
    /// @}

    /// @name Stock
    /// @{

    /**
     * @brief Adds a new batch and notifies the observers.
     * @param productId   Which product arrived
     * @param quantity    How many units, must be positive
     * @param receivedOn  The delivery date
     * @param expiry      Printed expiry date; if empty, perishable products get
     *                    received date + shelf life automatically
     * @return The batch that was added
     * @throws std::out_of_range if there is no such product
     * @throws std::invalid_argument if the quantity is not positive, the product does
     *         not expire but an expiry date was given, or the expiry is before the delivery
     */
    Batch receive(int productId, int quantity, const Date& receivedOn,
                  std::optional<Date> expiry = std::nullopt);

    /**
     * @brief Takes items out, batch by batch, in the order the picking strategy chooses,
     *        then notifies the observers.
     * @return How much was taken from each batch, in the order they were used
     * @throws std::runtime_error if there is not enough stock (nothing is changed)
     * @throws std::invalid_argument if the quantity is not positive
     */
    std::vector<Batch> ship(int productId, int quantity);

    /**
     * @brief Removes one exact batch that was received earlier (used to undo a receive).
     * @throws std::logic_error if the batch is no longer in stock unchanged
     */
    void removeBatch(int productId, const Batch& batch);

    /// @brief Puts shipped quantities back into their batches (used to undo a shipment).
    void restoreBatches(int productId, const std::vector<Batch>& parts);

    /// @brief Total units of a product over all its batches.
    int stockOf(int productId) const;
    /// @brief The batches of a product that are in stock.
    const std::vector<Batch>& batchesOf(int productId) const;
    /// @}

    /// @name Picking strategy
    /// @{

    /// @throws std::invalid_argument if @p strategy is empty
    void setPickingStrategy(std::unique_ptr<PickingStrategy> strategy);
    /// @brief The strategy currently in use.
    const PickingStrategy& pickingStrategy() const { return *strategy_; }
    /// @}

    /// @name Observers
    /// The Inventory does not own its observers: they must live longer than
    /// the Inventory, or be removed before they are destroyed.
    /// @{
    void addObserver(StockObserver& observer);     ///< Subscribes (only once per observer)
    void removeObserver(StockObserver& observer);  ///< Unsubscribes
    /// @}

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
