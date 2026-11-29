/**
 * @file StockObserver.h
 * @brief Observer pattern: objects that react to stock changes.
 */
#pragma once
#include <ostream>
#include <string>
#include <vector>

#include "Product.h"

/**
 * @brief The observer interface of the **Observer** pattern (GoF, behavioral).
 *
 * The Inventory (the subject) announces every stock change to all subscribed
 * observers. It does not know what they do with it: "don't call us, we'll
 * call you" (Hollywood Principle).
 */
class StockObserver {
public:
    virtual ~StockObserver() = default;

    /**
     * @brief Called by the Inventory after the stock of a product has changed.
     * @param product      The product whose stock changed
     * @param newQuantity  Its total stock after the change
     */
    virtual void onStockChanged(const Product& product, int newQuantity) = 0;
};

/// @brief Prints a warning when a product falls below its minimum stock or runs out.
class LowStockAlert : public StockObserver {
public:
    /// @param output Where the warnings are written, e.g. std::cout
    explicit LowStockAlert(std::ostream& output);
    void onStockChanged(const Product& product, int newQuantity) override;

private:
    std::ostream& output_;
};

/// @brief Keeps a written history of every stock change.
class StockChangeLog : public StockObserver {
public:
    void onStockChanged(const Product& product, int newQuantity) override;
    /// @brief All changes so far, oldest first, e.g. "Milk: stock is now 30".
    const std::vector<std::string>& entries() const { return entries_; }

private:
    std::vector<std::string> entries_;
};
