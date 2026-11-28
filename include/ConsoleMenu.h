#pragma once
#include <iosfwd>
#include <optional>
#include <string>

#include "Date.h"
#include "WarehouseService.h"

// The text menu the user sees. It only reads input, calls the
// WarehouseService facade and prints the results. It contains no
// warehouse logic itself.
//
// Input and output streams are passed in, so the menu can be tested
// with prepared text instead of a real keyboard.
class ConsoleMenu {
public:
    ConsoleMenu(WarehouseService& service, std::istream& input, std::ostream& output,
                Date today = Date::today());

    // Shows the menu until the user chooses 0 or the input ends
    void run();

private:
    void showMenu() const;
    void addProduct();
    void receiveStock();
    void shipStock();
    void changePickingRule();
    void undoLastAction();
    void showInventory() const;
    void showChangeLog() const;
    void loadSampleData();

    // Input helpers. They ask again until the answer is valid.
    std::string readLine(const std::string& prompt);
    int readInt(const std::string& prompt, int min, int max);
    std::optional<Date> readOptionalDate(const std::string& prompt);

    WarehouseService& service_;
    std::istream& in_;
    std::ostream& out_;
    Date today_;
};
