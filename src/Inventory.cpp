#include "Inventory.h"

#include <algorithm>
#include <iterator>
#include <stdexcept>
#include <string>
#include <utility>

Inventory::Inventory() : strategy_(std::make_unique<FifoStrategy>()) {}

// ----- Products -----

void Inventory::addProduct(std::unique_ptr<Product> product) {
    if (!product) {
        throw std::invalid_argument("Product must not be empty");
    }
    const int id = product->id();
    if (hasProduct(id)) {
        throw std::invalid_argument("A product with id " + std::to_string(id) + " already exists");
    }
    entries_[id] = Entry{std::move(product), {}};
}

bool Inventory::hasProduct(int productId) const {
    return entries_.count(productId) > 0;
}

const Product& Inventory::product(int productId) const {
    return *entry(productId).product;
}

std::vector<const Product*> Inventory::products() const {
    std::vector<const Product*> result;
    for (const auto& [id, item] : entries_) {
        result.push_back(item.product.get());
    }
    return result;
}

// ----- Stock -----

Batch Inventory::receive(int productId, int quantity, const Date& receivedOn,
                         std::optional<Date> expiry) {
    Entry& item = entry(productId);
    if (quantity <= 0) {
        throw std::invalid_argument("Quantity must be positive");
    }

    // Each product type knows its own default expiry (polymorphism)
    const std::optional<Date> defaultExpiry = item.product->defaultExpiry(receivedOn);
    if (expiry && !defaultExpiry) {
        throw std::invalid_argument(item.product->name() + " does not expire");
    }
    if (expiry && *expiry < receivedOn) {
        throw std::invalid_argument("Expiry date cannot be before the received date");
    }

    Batch batch{receivedOn, expiry ? expiry : defaultExpiry, quantity};
    item.batches.push_back(batch);
    notifyObservers(productId);
    return batch;
}

std::vector<Batch> Inventory::ship(int productId, int quantity) {
    Entry& item = entry(productId);
    if (quantity <= 0) {
        throw std::invalid_argument("Quantity must be positive");
    }
    if (quantity > stockOf(productId)) {
        throw std::runtime_error("Not enough stock of " + item.product->name() + ": requested " +
                                 std::to_string(quantity) + ", available " +
                                 std::to_string(stockOf(productId)));
    }

    std::vector<Batch> taken;
    int remaining = quantity;
    while (remaining > 0) {
        // The strategy decides which batch to use next
        const std::size_t index = strategy_->selectBatch(item.batches);
        Batch& batch = item.batches[index];

        const int amount = std::min(remaining, batch.quantity);
        taken.push_back(Batch{batch.received, batch.expiry, amount});
        batch.quantity -= amount;
        remaining -= amount;

        if (batch.quantity == 0) {
            item.batches.erase(item.batches.begin() + static_cast<std::ptrdiff_t>(index));
        }
    }
    notifyObservers(productId);
    return taken;
}

void Inventory::removeBatch(int productId, const Batch& batch) {
    Entry& item = entry(productId);
    // Search from the end: the batch we want is normally the newest one
    for (auto it = item.batches.rbegin(); it != item.batches.rend(); ++it) {
        if (it->received == batch.received && it->expiry == batch.expiry &&
            it->quantity == batch.quantity) {
            item.batches.erase(std::next(it).base());
            notifyObservers(productId);
            return;
        }
    }
    throw std::logic_error("Batch not found, it may already have been shipped");
}

void Inventory::restoreBatches(int productId, const std::vector<Batch>& parts) {
    Entry& item = entry(productId);
    for (const Batch& part : parts) {
        // Put the quantity back into the same batch if it still exists,
        // otherwise bring the whole batch back
        auto same = std::find_if(item.batches.begin(), item.batches.end(), [&](const Batch& b) {
            return b.received == part.received && b.expiry == part.expiry;
        });
        if (same != item.batches.end()) {
            same->quantity += part.quantity;
        } else {
            item.batches.push_back(part);
        }
    }
    notifyObservers(productId);
}

int Inventory::stockOf(int productId) const {
    int total = 0;
    for (const Batch& batch : entry(productId).batches) {
        total += batch.quantity;
    }
    return total;
}

const std::vector<Batch>& Inventory::batchesOf(int productId) const {
    return entry(productId).batches;
}

// ----- Strategy -----

void Inventory::setPickingStrategy(std::unique_ptr<PickingStrategy> strategy) {
    if (!strategy) {
        throw std::invalid_argument("Picking strategy must not be empty");
    }
    strategy_ = std::move(strategy);
}

// ----- Observers -----

void Inventory::addObserver(StockObserver& observer) {
    if (std::find(observers_.begin(), observers_.end(), &observer) == observers_.end()) {
        observers_.push_back(&observer);
    }
}

void Inventory::removeObserver(StockObserver& observer) {
    observers_.erase(std::remove(observers_.begin(), observers_.end(), &observer),
                     observers_.end());
}

void Inventory::notifyObservers(int productId) const {
    const Entry& item = entry(productId);
    const int quantity = stockOf(productId);
    for (StockObserver* observer : observers_) {
        observer->onStockChanged(*item.product, quantity);
    }
}

// ----- Helpers -----

Inventory::Entry& Inventory::entry(int productId) {
    auto it = entries_.find(productId);
    if (it == entries_.end()) {
        throw std::out_of_range("No product with id " + std::to_string(productId));
    }
    return it->second;
}

const Inventory::Entry& Inventory::entry(int productId) const {
    auto it = entries_.find(productId);
    if (it == entries_.end()) {
        throw std::out_of_range("No product with id " + std::to_string(productId));
    }
    return it->second;
}
