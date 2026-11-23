#pragma once
#include <optional>
#include <string>

#include "Date.h"

// Base class for every product in the warehouse.
// It is abstract: you cannot create a plain "Product",
// only one of the concrete types below.
class Product {
public:
    Product(int id, std::string name, int minStock);
    virtual ~Product() = default;

    int id() const { return id_; }
    const std::string& name() const { return name_; }
    int minStock() const { return minStock_; }  // below this -> low-stock alert (later)

    // Each product type answers these differently (polymorphism)
    virtual std::string type() const = 0;
    virtual std::string handlingInstructions() const = 0;

    // Expiry date of a batch received on the given day.
    // Most products never expire, so the default is "no date".
    virtual std::optional<Date> defaultExpiry(const Date& receivedOn) const;

private:
    int id_;
    std::string name_;
    int minStock_;
};

// A normal product, e.g. an office chair
class StandardProduct : public Product {
public:
    using Product::Product;  // reuse the base constructor
    std::string type() const override;
    std::string handlingInstructions() const override;
};

// Food or anything that expires
class PerishableProduct : public Product {
public:
    PerishableProduct(int id, std::string name, int minStock, int shelfLifeDays);
    int shelfLifeDays() const { return shelfLifeDays_; }
    std::string type() const override;
    std::string handlingInstructions() const override;
    std::optional<Date> defaultExpiry(const Date& receivedOn) const override;

private:
    int shelfLifeDays_;
};

// Breakable items, e.g. glass
class FragileProduct : public Product {
public:
    using Product::Product;
    std::string type() const override;
    std::string handlingInstructions() const override;
};

// Frozen food: a perishable product that must stay below freezing.
// It IS a perishable product, so it inherits the expiry behaviour.
class FrozenProduct : public PerishableProduct {
public:
    FrozenProduct(int id, std::string name, int minStock, int shelfLifeDays,
                  int storageTemperatureCelsius);
    int storageTemperatureCelsius() const { return storageTemperatureCelsius_; }
    std::string type() const override;
    std::string handlingInstructions() const override;

private:
    int storageTemperatureCelsius_;
};

// Dangerous goods, e.g. paint thinner ("Flammable") or batteries
class HazardousProduct : public Product {
public:
    HazardousProduct(int id, std::string name, int minStock, std::string hazardClass);
    const std::string& hazardClass() const { return hazardClass_; }
    std::string type() const override;
    std::string handlingInstructions() const override;

private:
    std::string hazardClass_;
};

// Large or heavy items, e.g. a washing machine
class BulkyProduct : public Product {
public:
    BulkyProduct(int id, std::string name, int minStock, double weightKg);
    double weightKg() const { return weightKg_; }
    std::string type() const override;
    std::string handlingInstructions() const override;

private:
    double weightKg_;
};
