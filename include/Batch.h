/**
 * @file Batch.h
 * @brief One delivery of a product.
 */
#pragma once
#include <optional>

#include "Date.h"

/**
 * @brief One delivery of a product.
 *
 * Example: "30 units of milk received on 2026-11-10, expiring on 2026-11-17".
 * Only perishable products have an expiry date.
 */
struct Batch {
    Date received;               ///< Day the batch arrived in the warehouse
    std::optional<Date> expiry;  ///< Expiry date, or empty if the product does not expire
    int quantity;                ///< Units left in this batch
};
