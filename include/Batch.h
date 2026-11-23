#pragma once
#include <optional>

#include "Date.h"

// One delivery of a product, e.g. "30 units of milk received on 2026-11-10,
// expiring on 2026-11-17". Only perishable products have an expiry date.
struct Batch {
    Date received;
    std::optional<Date> expiry;
    int quantity;
};
