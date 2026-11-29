/**
 * @file PickingStrategy.h
 * @brief Strategy pattern: the rules for choosing which batch to ship first.
 */
#pragma once
#include <cstddef>
#include <string>
#include <vector>

#include "Batch.h"

/**
 * @brief The interface of the **Strategy** pattern (GoF, behavioral).
 *
 * When a product has several batches in stock, which one is shipped first?
 * Each rule is its own class with this interface, so the Inventory can
 * switch rules at runtime without changing its own code
 * ("encapsulate what varies").
 */
class PickingStrategy {
public:
    virtual ~PickingStrategy() = default;

    /// @brief Human-readable name of the rule, e.g. "FIFO (oldest first)".
    virtual std::string name() const = 0;

    /**
     * @brief Chooses the batch to take items from next.
     * @param batches The batches in stock; must not be empty
     * @return The index of the chosen batch in @p batches
     */
    virtual std::size_t selectBatch(const std::vector<Batch>& batches) const = 0;
};

/// @brief FIFO, First In First Out: the oldest delivery leaves first.
class FifoStrategy : public PickingStrategy {
public:
    std::string name() const override;
    std::size_t selectBatch(const std::vector<Batch>& batches) const override;
};

/// @brief LIFO, Last In First Out: the newest delivery leaves first.
class LifoStrategy : public PickingStrategy {
public:
    std::string name() const override;
    std::size_t selectBatch(const std::vector<Batch>& batches) const override;
};

/**
 * @brief FEFO, First Expired First Out: the batch that expires soonest leaves first.
 *
 * Batches without an expiry date go last. If two batches expire on the same
 * day, the older one goes first.
 */
class FefoStrategy : public PickingStrategy {
public:
    std::string name() const override;
    std::size_t selectBatch(const std::vector<Batch>& batches) const override;
};
