/**
 * @file ProductFactory.h
 * @brief Factory Method pattern: one factory per product category.
 */
#pragma once
#include <memory>
#include <string>

#include "Product.h"

/**
 * @brief The "Creator" of the **Factory Method** pattern (GoF, creational).
 *
 * ProductFactory declares the factory method createProduct(). Each subclass
 * decides which concrete Product class is created. Code that uses a factory
 * only knows the ProductFactory and Product interfaces, so a new category
 * can be added without changing existing code (open-closed principle).
 */
class ProductFactory {
public:
    virtual ~ProductFactory() = default;

    /**
     * @brief The factory method.
     * @param id        Unique, positive product number
     * @param name      Product name
     * @param minStock  Minimum stock before a low-stock alert
     * @return The new product
     * @throws std::invalid_argument if the product data is invalid
     */
    virtual std::unique_ptr<Product> createProduct(int id, const std::string& name,
                                                   int minStock) const = 0;
};

/// @brief Creates StandardProduct objects.
class StandardProductFactory : public ProductFactory {
public:
    std::unique_ptr<Product> createProduct(int id, const std::string& name,
                                           int minStock) const override;
};

/// @brief Creates PerishableProduct objects with a fixed shelf life.
class PerishableProductFactory : public ProductFactory {
public:
    explicit PerishableProductFactory(int shelfLifeDays);
    std::unique_ptr<Product> createProduct(int id, const std::string& name,
                                           int minStock) const override;

private:
    int shelfLifeDays_;
};

/// @brief Creates FragileProduct objects.
class FragileProductFactory : public ProductFactory {
public:
    std::unique_ptr<Product> createProduct(int id, const std::string& name,
                                           int minStock) const override;
};

/// @brief Creates FrozenProduct objects with a shelf life and storage temperature.
class FrozenProductFactory : public ProductFactory {
public:
    explicit FrozenProductFactory(int shelfLifeDays, int storageTemperatureCelsius = -18);
    std::unique_ptr<Product> createProduct(int id, const std::string& name,
                                           int minStock) const override;

private:
    int shelfLifeDays_;
    int storageTemperatureCelsius_;
};

/// @brief Creates HazardousProduct objects of one hazard class.
class HazardousProductFactory : public ProductFactory {
public:
    explicit HazardousProductFactory(std::string hazardClass);
    std::unique_ptr<Product> createProduct(int id, const std::string& name,
                                           int minStock) const override;

private:
    std::string hazardClass_;
};

/// @brief Creates BulkyProduct objects of one weight.
class BulkyProductFactory : public ProductFactory {
public:
    explicit BulkyProductFactory(double weightKg);
    std::unique_ptr<Product> createProduct(int id, const std::string& name,
                                           int minStock) const override;

private:
    double weightKg_;
};
