#pragma once
#include <ostream>
#include <string>
#include <vector>

#include "Product.h"

// ============================================================
//  OBSERVER pattern (GoF, behavioral)
//
//  The Inventory (the "subject") announces every stock change.
//  Any number of observers can subscribe and react in their own
//  way. The Inventory does not know what the observers do:
//  "Don't call us, we'll call you" (Hollywood Principle).
// ============================================================
class StockObserver {
public:
    virtual ~StockObserver() = default;

    // Called by the Inventory after the stock of a product has changed
    virtual void onStockChanged(const Product& product, int newQuantity) = 0;
};

// Prints a warning when a product falls below its minimum stock
class LowStockAlert : public StockObserver {
public:
    explicit LowStockAlert(std::ostream& output);
    void onStockChanged(const Product& product, int newQuantity) override;

private:
    std::ostream& output_;
};

// Keeps a written history of every stock change
class StockChangeLog : public StockObserver {
public:
    void onStockChanged(const Product& product, int newQuantity) override;
    const std::vector<std::string>& entries() const { return entries_; }

private:
    std::vector<std::string> entries_;
};
