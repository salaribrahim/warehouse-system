#include "PickingStrategy.h"

#include <algorithm>
#include <iterator>

// ----- FIFO -----
std::string FifoStrategy::name() const { return "FIFO (oldest first)"; }

std::size_t FifoStrategy::selectBatch(const std::vector<Batch>& batches) const {
    auto oldest = std::min_element(batches.begin(), batches.end(),
                                   [](const Batch& a, const Batch& b) {
                                       return a.received < b.received;
                                   });
    return static_cast<std::size_t>(std::distance(batches.begin(), oldest));
}

// ----- LIFO -----
std::string LifoStrategy::name() const { return "LIFO (newest first)"; }

std::size_t LifoStrategy::selectBatch(const std::vector<Batch>& batches) const {
    auto newest = std::min_element(batches.begin(), batches.end(),
                                   [](const Batch& a, const Batch& b) {
                                       return a.received > b.received;
                                   });
    return static_cast<std::size_t>(std::distance(batches.begin(), newest));
}

// ----- FEFO -----
std::string FefoStrategy::name() const { return "FEFO (first expired first)"; }

std::size_t FefoStrategy::selectBatch(const std::vector<Batch>& batches) const {
    auto expiresFirst = std::min_element(
        batches.begin(), batches.end(), [](const Batch& a, const Batch& b) {
            if (a.expiry && b.expiry && *a.expiry != *b.expiry) {
                return *a.expiry < *b.expiry;
            }
            if (a.expiry.has_value() != b.expiry.has_value()) {
                return a.expiry.has_value();  // a batch with a date goes before one without
            }
            return a.received < b.received;  // same expiry: oldest first
        });
    return static_cast<std::size_t>(std::distance(batches.begin(), expiresFirst));
}
