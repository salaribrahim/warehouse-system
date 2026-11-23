#include "Product.h"

#include <sstream>
#include <stdexcept>
#include <utility>

Product::Product(int id, std::string name, int minStock)
    : id_(id), name_(std::move(name)), minStock_(minStock) {
    if (id_ <= 0) {
        throw std::invalid_argument("Product id must be positive");
    }
    if (name_.empty()) {
        throw std::invalid_argument("Product name must not be empty");
    }
    if (minStock_ < 0) {
        throw std::invalid_argument("Minimum stock must not be negative");
    }
}

std::optional<Date> Product::defaultExpiry(const Date& /*receivedOn*/) const {
    return std::nullopt;
}

// ----- StandardProduct -----
std::string StandardProduct::type() const { return "Standard"; }

std::string StandardProduct::handlingInstructions() const {
    return "Store on regular shelves.";
}

// ----- PerishableProduct -----
PerishableProduct::PerishableProduct(int id, std::string name, int minStock, int shelfLifeDays)
    : Product(id, std::move(name), minStock), shelfLifeDays_(shelfLifeDays) {
    if (shelfLifeDays_ <= 0) {
        throw std::invalid_argument("Shelf life must be at least 1 day");
    }
}

std::string PerishableProduct::type() const { return "Perishable"; }

std::string PerishableProduct::handlingInstructions() const {
    return "Keep cool. Shelf life: " + std::to_string(shelfLifeDays_) + " days.";
}

std::optional<Date> PerishableProduct::defaultExpiry(const Date& receivedOn) const {
    return receivedOn.addDays(shelfLifeDays_);
}

// ----- FragileProduct -----
std::string FragileProduct::type() const { return "Fragile"; }

std::string FragileProduct::handlingInstructions() const {
    return "Handle with care. Do not stack heavy items on top.";
}

// ----- FrozenProduct -----
FrozenProduct::FrozenProduct(int id, std::string name, int minStock, int shelfLifeDays,
                             int storageTemperatureCelsius)
    : PerishableProduct(id, std::move(name), minStock, shelfLifeDays),
      storageTemperatureCelsius_(storageTemperatureCelsius) {
    if (storageTemperatureCelsius_ >= 0) {
        throw std::invalid_argument("Frozen storage temperature must be below 0 C");
    }
}

std::string FrozenProduct::type() const { return "Frozen"; }

std::string FrozenProduct::handlingInstructions() const {
    return "Keep frozen at " + std::to_string(storageTemperatureCelsius_) +
           " C. Shelf life: " + std::to_string(shelfLifeDays()) + " days.";
}

// ----- HazardousProduct -----
HazardousProduct::HazardousProduct(int id, std::string name, int minStock, std::string hazardClass)
    : Product(id, std::move(name), minStock), hazardClass_(std::move(hazardClass)) {
    if (hazardClass_.empty()) {
        throw std::invalid_argument("Hazard class must not be empty");
    }
}

std::string HazardousProduct::type() const { return "Hazardous"; }

std::string HazardousProduct::handlingInstructions() const {
    return "DANGER (" + hazardClass_ + "): store in the safety area, wear protective gear.";
}

// ----- BulkyProduct -----
BulkyProduct::BulkyProduct(int id, std::string name, int minStock, double weightKg)
    : Product(id, std::move(name), minStock), weightKg_(weightKg) {
    if (weightKg_ <= 0) {
        throw std::invalid_argument("Weight must be positive");
    }
}

std::string BulkyProduct::type() const { return "Bulky"; }

std::string BulkyProduct::handlingInstructions() const {
    std::ostringstream text;
    text << "Heavy item (" << weightKg_ << " kg): use a forklift, store on the floor level.";
    return text.str();
}
