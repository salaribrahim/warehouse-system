#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>
#include <vector>

#include "ProductFactory.h"

// ----- Each factory creates the right product type -----

TEST(ProductFactoryTest, StandardFactoryCreatesStandardProduct) {
    StandardProductFactory factory;
    auto product = factory.createProduct(1, "Office chair", 5);

    EXPECT_EQ(product->type(), "Standard");
    EXPECT_EQ(product->id(), 1);
    EXPECT_EQ(product->name(), "Office chair");
    EXPECT_EQ(product->minStock(), 5);
}

TEST(ProductFactoryTest, PerishableFactoryCreatesPerishableProductWithShelfLife) {
    PerishableProductFactory factory(7);
    auto product = factory.createProduct(2, "Milk", 20);

    EXPECT_EQ(product->type(), "Perishable");
    // The real object behind the Product pointer is a PerishableProduct
    auto* perishable = dynamic_cast<PerishableProduct*>(product.get());
    ASSERT_NE(perishable, nullptr);
    EXPECT_EQ(perishable->shelfLifeDays(), 7);
}

TEST(ProductFactoryTest, FragileFactoryCreatesFragileProduct) {
    FragileProductFactory factory;
    auto product = factory.createProduct(3, "Glass cups", 10);

    EXPECT_EQ(product->type(), "Fragile");
}

TEST(ProductFactoryTest, FrozenFactoryCreatesFrozenProduct) {
    FrozenProductFactory factory(90, -20);
    auto product = factory.createProduct(4, "Frozen peas", 15);

    EXPECT_EQ(product->type(), "Frozen");
    auto* frozen = dynamic_cast<FrozenProduct*>(product.get());
    ASSERT_NE(frozen, nullptr);
    EXPECT_EQ(frozen->storageTemperatureCelsius(), -20);
    EXPECT_EQ(frozen->shelfLifeDays(), 90);
}

TEST(ProductFactoryTest, FrozenProductIsAlsoPerishable) {
    // Liskov substitution: a FrozenProduct can be used wherever a PerishableProduct is expected
    auto product = FrozenProductFactory(30).createProduct(4, "Ice cream", 5);

    EXPECT_NE(dynamic_cast<PerishableProduct*>(product.get()), nullptr);
    EXPECT_EQ(*product->defaultExpiry(Date(2026, 11, 1)), Date(2026, 12, 1));
}

TEST(ProductFactoryTest, HazardousFactoryCreatesHazardousProduct) {
    HazardousProductFactory factory("Flammable");
    auto product = factory.createProduct(5, "Paint thinner", 4);

    EXPECT_EQ(product->type(), "Hazardous");
    auto* hazardous = dynamic_cast<HazardousProduct*>(product.get());
    ASSERT_NE(hazardous, nullptr);
    EXPECT_EQ(hazardous->hazardClass(), "Flammable");
}

TEST(ProductFactoryTest, BulkyFactoryCreatesBulkyProduct) {
    BulkyProductFactory factory(70.5);
    auto product = factory.createProduct(6, "Washing machine", 2);

    EXPECT_EQ(product->type(), "Bulky");
    auto* bulky = dynamic_cast<BulkyProduct*>(product.get());
    ASSERT_NE(bulky, nullptr);
    EXPECT_EQ(bulky->weightKg(), 70.5);
}

// ----- The calling code only needs the ProductFactory interface -----

TEST(ProductFactoryTest, FactoriesCanBeUsedThroughTheBaseInterface) {
    std::vector<std::unique_ptr<ProductFactory>> factories;
    factories.push_back(std::make_unique<StandardProductFactory>());
    factories.push_back(std::make_unique<PerishableProductFactory>(5));
    factories.push_back(std::make_unique<FragileProductFactory>());
    factories.push_back(std::make_unique<FrozenProductFactory>(60));
    factories.push_back(std::make_unique<HazardousProductFactory>("Corrosive"));
    factories.push_back(std::make_unique<BulkyProductFactory>(40.0));

    std::vector<std::string> types;
    for (const auto& factory : factories) {
        types.push_back(factory->createProduct(1, "Item", 0)->type());
    }

    EXPECT_EQ(types, (std::vector<std::string>{"Standard", "Perishable", "Fragile", "Frozen",
                                               "Hazardous", "Bulky"}));
}

// ----- Invalid data is rejected -----

TEST(ProductTest, EmptyNameIsRejected) {
    StandardProductFactory factory;
    EXPECT_THROW(factory.createProduct(1, "", 5), std::invalid_argument);
}

TEST(ProductTest, NegativeMinimumStockIsRejected) {
    StandardProductFactory factory;
    EXPECT_THROW(factory.createProduct(1, "Chair", -1), std::invalid_argument);
}

TEST(ProductTest, NonPositiveIdIsRejected) {
    FragileProductFactory factory;
    EXPECT_THROW(factory.createProduct(0, "Glass", 1), std::invalid_argument);
}

TEST(ProductTest, ZeroShelfLifeIsRejected) {
    PerishableProductFactory factory(0);
    EXPECT_THROW(factory.createProduct(1, "Milk", 1), std::invalid_argument);
}

TEST(ProductTest, InvalidCategoryDataIsRejected) {
    EXPECT_THROW(FrozenProductFactory(30, 4).createProduct(1, "Fish", 1),
                 std::invalid_argument);  // 4 C is not frozen
    EXPECT_THROW(HazardousProductFactory("").createProduct(1, "Acid", 1), std::invalid_argument);
    EXPECT_THROW(BulkyProductFactory(0).createProduct(1, "Sofa", 1), std::invalid_argument);
}
