/**
 * @file Product.h
 * @brief The product types stored in the warehouse.
 */
#pragma once
#include <optional>
#include <string>

#include "Date.h"

/**
 * @brief Base class for every product in the warehouse.
 *
 * Product is abstract: only the concrete types below can be created.
 * Each type answers type() and handlingInstructions() in its own way
 * (polymorphism).
 */
class Product {
public:
    /**
     * @param id        Unique, positive product number
     * @param name      Product name, not empty
     * @param minStock  Below this stock level a low-stock alert is raised
     * @throws std::invalid_argument if any value is invalid
     */
    Product(int id, std::string name, int minStock);
    virtual ~Product() = default;

    int id() const { return id_; }                      ///< Unique product number
    const std::string& name() const { return name_; }   ///< Product name
    int minStock() const { return minStock_; }          ///< Minimum stock before an alert

    /// @brief Name of the product category, e.g. "Perishable".
    virtual std::string type() const = 0;
    /// @brief How warehouse staff should handle this product.
    virtual std::string handlingInstructions() const = 0;

    /**
     * @brief Expiry date of a batch received on @p receivedOn.
     * @return The default is "no date", because most products never expire.
     */
    virtual std::optional<Date> defaultExpiry(const Date& receivedOn) const;

private:
    int id_;
    std::string name_;
    int minStock_;
};

/// @brief A normal product, e.g. an office chair.
class StandardProduct : public Product {
public:
    using Product::Product;
    std::string type() const override;
    std::string handlingInstructions() const override;
};

/// @brief Food or anything else that expires after a number of days.
class PerishableProduct : public Product {
public:
    /// @throws std::invalid_argument if @p shelfLifeDays is less than 1
    PerishableProduct(int id, std::string name, int minStock, int shelfLifeDays);
    int shelfLifeDays() const { return shelfLifeDays_; }  ///< Days until a new batch expires
    std::string type() const override;
    std::string handlingInstructions() const override;
    /// @brief Received date plus the shelf life.
    std::optional<Date> defaultExpiry(const Date& receivedOn) const override;

private:
    int shelfLifeDays_;
};

/// @brief Breakable items, e.g. glass.
class FragileProduct : public Product {
public:
    using Product::Product;
    std::string type() const override;
    std::string handlingInstructions() const override;
};

/**
 * @brief Frozen food: a perishable product that must stay below freezing.
 *
 * It *is* a perishable product, so it inherits the expiry behaviour
 * (Liskov substitution principle).
 */
class FrozenProduct : public PerishableProduct {
public:
    /// @throws std::invalid_argument if the temperature is not below 0 C
    FrozenProduct(int id, std::string name, int minStock, int shelfLifeDays,
                  int storageTemperatureCelsius);
    int storageTemperatureCelsius() const { return storageTemperatureCelsius_; }  ///< In C
    std::string type() const override;
    std::string handlingInstructions() const override;

private:
    int storageTemperatureCelsius_;
};

/// @brief Dangerous goods, e.g. paint thinner ("Flammable").
class HazardousProduct : public Product {
public:
    /// @throws std::invalid_argument if @p hazardClass is empty
    HazardousProduct(int id, std::string name, int minStock, std::string hazardClass);
    const std::string& hazardClass() const { return hazardClass_; }  ///< e.g. "Flammable"
    std::string type() const override;
    std::string handlingInstructions() const override;

private:
    std::string hazardClass_;
};

/// @brief Large or heavy items, e.g. a washing machine.
class BulkyProduct : public Product {
public:
    /// @throws std::invalid_argument if @p weightKg is not positive
    BulkyProduct(int id, std::string name, int minStock, double weightKg);
    double weightKg() const { return weightKg_; }  ///< Weight of one unit in kg
    std::string type() const override;
    std::string handlingInstructions() const override;

private:
    double weightKg_;
};
