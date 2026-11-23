#pragma once
#include <cstddef>
#include <string>
#include <vector>

#include "Batch.h"

// ============================================================
//  STRATEGY pattern (GoF, behavioral)
//
//  When we ship a product that has several batches in stock,
//  which batch do we take from first? There are different rules.
//  Each rule is its own class with the same interface, so the
//  Inventory can switch rules at runtime without changing its code.
// ============================================================
class PickingStrategy {
public:
    virtual ~PickingStrategy() = default;

    virtual std::string name() const = 0;

    // Returns the index of the batch to take items from next.
    // Precondition: batches is not empty.
    virtual std::size_t selectBatch(const std::vector<Batch>& batches) const = 0;
};

// FIFO: First In, First Out. The oldest delivery leaves first.
class FifoStrategy : public PickingStrategy {
public:
    std::string name() const override;
    std::size_t selectBatch(const std::vector<Batch>& batches) const override;
};

// LIFO: Last In, First Out. The newest delivery leaves first
// (e.g. heavy goods stacked on top of each other).
class LifoStrategy : public PickingStrategy {
public:
    std::string name() const override;
    std::size_t selectBatch(const std::vector<Batch>& batches) const override;
};

// FEFO: First Expired, First Out. The batch that expires soonest leaves
// first, so less food goes to waste. Batches without an expiry date go last.
class FefoStrategy : public PickingStrategy {
public:
    std::string name() const override;
    std::size_t selectBatch(const std::vector<Batch>& batches) const override;
};
