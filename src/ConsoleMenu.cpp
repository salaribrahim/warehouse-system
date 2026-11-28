#include "ConsoleMenu.h"

#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

namespace {

// Thrown when the input ends (e.g. Ctrl+Z), so the menu can stop cleanly
struct InputEnded {};

const int kMaxNumber = std::numeric_limits<int>::max();

std::string statusOf(int stock, int minStock) {
    if (stock == 0) return "OUT";
    if (stock < minStock) return "LOW";
    return "OK";
}

}  // namespace

ConsoleMenu::ConsoleMenu(WarehouseService& service, std::istream& input, std::ostream& output,
                         Date today)
    : service_(service), in_(input), out_(output), today_(today) {}

// ----- Main loop -----

void ConsoleMenu::run() {
    out_ << "Welcome to the Warehouse System. Today is " << today_.toString() << ".\n";
    try {
        while (true) {
            showMenu();
            const int choice = readInt("> ", 0, 8);
            if (choice == 0) {
                out_ << "Goodbye!\n";
                return;
            }
            try {
                switch (choice) {
                    case 1: addProduct(); break;
                    case 2: receiveStock(); break;
                    case 3: shipStock(); break;
                    case 4: changePickingRule(); break;
                    case 5: undoLastAction(); break;
                    case 6: showInventory(); break;
                    case 7: showChangeLog(); break;
                    case 8: loadSampleData(); break;
                }
            } catch (const std::exception& error) {
                // Any rule broken by the user's input ends up here,
                // the program keeps running
                out_ << "Error: " << error.what() << "\n";
            }
        }
    } catch (const InputEnded&) {
        out_ << "\nInput ended. Goodbye!\n";
    }
}

void ConsoleMenu::showMenu() const {
    out_ << "\n====== WAREHOUSE SYSTEM ======\n"
         << " 1) Add product\n"
         << " 2) Receive stock\n"
         << " 3) Ship stock\n"
         << " 4) Change picking rule   [now: " << service_.pickingRuleName() << "]\n"
         << " 5) Undo last action\n"
         << " 6) Show inventory\n"
         << " 7) Show change history\n"
         << " 8) Load sample data\n"
         << " 0) Exit\n";
}

// ----- Actions -----

void ConsoleMenu::addProduct() {
    out_ << "Category: 1) Standard  2) Perishable  3) Fragile  4) Frozen  5) Hazardous"
            "  6) Bulky\n";
    const int choice = readInt("Category: ", 1, 6);
    const std::string name = readLine("Name: ");
    const int minStock = readInt("Minimum stock: ", 0, kMaxNumber);

    ProductOptions options;
    ProductCategory category = ProductCategory::Standard;
    switch (choice) {
        case 1: category = ProductCategory::Standard; break;
        case 2:
            category = ProductCategory::Perishable;
            options.shelfLifeDays = readInt("Shelf life (days): ", 1, kMaxNumber);
            break;
        case 3: category = ProductCategory::Fragile; break;
        case 4:
            category = ProductCategory::Frozen;
            options.shelfLifeDays = readInt("Shelf life (days): ", 1, kMaxNumber);
            options.storageTemperatureCelsius =
                readInt("Storage temperature (C, below 0): ", -100, -1);
            break;
        case 5:
            category = ProductCategory::Hazardous;
            options.hazardClass = readLine("Hazard class (e.g. Flammable): ");
            break;
        case 6:
            category = ProductCategory::Bulky;
            options.weightKg = readInt("Weight (kg): ", 1, kMaxNumber);
            break;
    }

    const int id = service_.addProduct(category, name, minStock, options);
    const Product& product = service_.inventory().product(id);
    out_ << "Added product #" << id << ": " << product.name() << " [" << product.type()
         << "]\n";
}

void ConsoleMenu::receiveStock() {
    const int id = readInt("Product id: ", 1, kMaxNumber);
    const std::string name = service_.inventory().product(id).name();  // checks the id
    const int quantity = readInt("Quantity: ", 1, kMaxNumber);
    const Date received =
        readOptionalDate("Received on (YYYY-MM-DD, Enter = today): ").value_or(today_);
    const std::optional<Date> expiry =
        readOptionalDate("Expiry date (YYYY-MM-DD, Enter = automatic): ");

    service_.receive(id, quantity, received, expiry);
    out_ << "Received " << quantity << " x " << name << ". Stock is now "
         << service_.inventory().stockOf(id) << ".\n";
}

void ConsoleMenu::shipStock() {
    const int id = readInt("Product id: ", 1, kMaxNumber);
    const std::string name = service_.inventory().product(id).name();
    const int quantity = readInt("Quantity: ", 1, kMaxNumber);

    const std::vector<Batch> taken = service_.ship(id, quantity);
    out_ << "Shipped " << quantity << " x " << name << " using " << service_.pickingRuleName()
         << ":\n";
    for (const Batch& part : taken) {
        out_ << "  " << part.quantity << " from the batch received " << part.received.toString()
             << "\n";
    }
}

void ConsoleMenu::changePickingRule() {
    out_ << "1) FIFO (oldest first)  2) LIFO (newest first)  3) FEFO (first expired first)\n";
    const int choice = readInt("Rule: ", 1, 3);
    service_.setPickingRule(choice == 1   ? PickingRule::Fifo
                            : choice == 2 ? PickingRule::Lifo
                                          : PickingRule::Fefo);
    out_ << "Picking rule is now " << service_.pickingRuleName() << ".\n";
}

void ConsoleMenu::undoLastAction() {
    if (!service_.canUndo()) {
        out_ << "Nothing to undo.\n";
        return;
    }
    out_ << "Undone: " << service_.undo() << "\n";
}

void ConsoleMenu::showInventory() const {
    const Inventory& inventory = service_.inventory();
    if (inventory.products().empty()) {
        out_ << "The warehouse is empty. Choose 1 to add a product or 8 to load sample data.\n";
        return;
    }

    out_ << std::left << std::setw(4) << "ID" << std::setw(18) << "Product" << std::setw(12)
         << "Type" << std::right << std::setw(7) << "Stock" << std::setw(6) << "Min"
         << "  Status\n";
    out_ << std::string(55, '-') << "\n";
    for (const Product* product : inventory.products()) {
        const int stock = inventory.stockOf(product->id());
        out_ << std::left << std::setw(4) << product->id() << std::setw(18) << product->name()
             << std::setw(12) << product->type() << std::right << std::setw(7) << stock
             << std::setw(6) << product->minStock() << "  "
             << statusOf(stock, product->minStock()) << "\n";
        for (const Batch& batch : inventory.batchesOf(product->id())) {
            out_ << "      batch: " << batch.quantity << " received " << batch.received.toString();
            if (batch.expiry) {
                out_ << ", expires " << batch.expiry->toString();
            }
            out_ << "\n";
        }
    }
    out_ << std::left;  // restore default alignment
}

void ConsoleMenu::showChangeLog() const {
    const auto& entries = service_.changeLog();
    if (entries.empty()) {
        out_ << "No stock changes yet.\n";
        return;
    }
    for (const std::string& entry : entries) {
        out_ << "  " << entry << "\n";
    }
}

void ConsoleMenu::loadSampleData() {
    service_.loadSampleData(today_);
    out_ << "Loaded " << service_.inventory().products().size()
         << " sample products. Choose 6 to see them.\n";
}

// ----- Input helpers -----

std::string ConsoleMenu::readLine(const std::string& prompt) {
    out_ << prompt;
    std::string line;
    if (!std::getline(in_, line)) {
        throw InputEnded{};
    }
    // Remove a Windows carriage return and surrounding spaces
    const auto first = line.find_first_not_of(" \t\r");
    const auto last = line.find_last_not_of(" \t\r");
    return first == std::string::npos ? "" : line.substr(first, last - first + 1);
}

int ConsoleMenu::readInt(const std::string& prompt, int min, int max) {
    while (true) {
        const std::string text = readLine(prompt);
        try {
            std::size_t used = 0;
            const int value = std::stoi(text, &used);
            if (used == text.size() && value >= min && value <= max) {
                return value;
            }
        } catch (const std::exception&) {
            // not a number: fall through and ask again
        }
        out_ << "Please enter a whole number";
        if (max == kMaxNumber) {
            out_ << " of at least " << min << ".\n";
        } else {
            out_ << " from " << min << " to " << max << ".\n";
        }
    }
}

std::optional<Date> ConsoleMenu::readOptionalDate(const std::string& prompt) {
    while (true) {
        const std::string text = readLine(prompt);
        if (text.empty()) {
            return std::nullopt;
        }
        try {
            return Date::fromString(text);
        } catch (const std::invalid_argument&) {
            out_ << "Please write the date as YYYY-MM-DD, e.g. " << today_.toString() << ".\n";
        }
    }
}
