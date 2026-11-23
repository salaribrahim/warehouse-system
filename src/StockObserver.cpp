#include "StockObserver.h"

#include <string>

// ----- LowStockAlert -----
LowStockAlert::LowStockAlert(std::ostream& output) : output_(output) {}

void LowStockAlert::onStockChanged(const Product& product, int newQuantity) {
    if (newQuantity == 0) {
        output_ << "OUT OF STOCK: " << product.name() << " (minimum " << product.minStock()
                << ")\n";
    } else if (newQuantity < product.minStock()) {
        output_ << "LOW STOCK: " << product.name() << " has " << newQuantity << " left (minimum "
                << product.minStock() << ")\n";
    }
}

// ----- StockChangeLog -----
void StockChangeLog::onStockChanged(const Product& product, int newQuantity) {
    entries_.push_back(product.name() + ": stock is now " + std::to_string(newQuantity));
}
