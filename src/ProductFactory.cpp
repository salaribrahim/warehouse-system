#include "ProductFactory.h"

#include <utility>

std::unique_ptr<Product> StandardProductFactory::createProduct(int id, const std::string& name,
                                                               int minStock) const {
    return std::make_unique<StandardProduct>(id, name, minStock);
}

PerishableProductFactory::PerishableProductFactory(int shelfLifeDays)
    : shelfLifeDays_(shelfLifeDays) {}

std::unique_ptr<Product> PerishableProductFactory::createProduct(int id, const std::string& name,
                                                                 int minStock) const {
    return std::make_unique<PerishableProduct>(id, name, minStock, shelfLifeDays_);
}

std::unique_ptr<Product> FragileProductFactory::createProduct(int id, const std::string& name,
                                                              int minStock) const {
    return std::make_unique<FragileProduct>(id, name, minStock);
}

FrozenProductFactory::FrozenProductFactory(int shelfLifeDays, int storageTemperatureCelsius)
    : shelfLifeDays_(shelfLifeDays), storageTemperatureCelsius_(storageTemperatureCelsius) {}

std::unique_ptr<Product> FrozenProductFactory::createProduct(int id, const std::string& name,
                                                             int minStock) const {
    return std::make_unique<FrozenProduct>(id, name, minStock, shelfLifeDays_,
                                           storageTemperatureCelsius_);
}

HazardousProductFactory::HazardousProductFactory(std::string hazardClass)
    : hazardClass_(std::move(hazardClass)) {}

std::unique_ptr<Product> HazardousProductFactory::createProduct(int id, const std::string& name,
                                                                int minStock) const {
    return std::make_unique<HazardousProduct>(id, name, minStock, hazardClass_);
}

BulkyProductFactory::BulkyProductFactory(double weightKg) : weightKg_(weightKg) {}

std::unique_ptr<Product> BulkyProductFactory::createProduct(int id, const std::string& name,
                                                            int minStock) const {
    return std::make_unique<BulkyProduct>(id, name, minStock, weightKg_);
}
