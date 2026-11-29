/**
 * @file ConsoleMenu.h
 * @brief The text menu the user sees.
 */
#pragma once
#include <iosfwd>
#include <optional>
#include <string>

#include "Date.h"
#include "WarehouseService.h"

/**
 * @brief The text menu the user sees.
 *
 * It only reads input, calls the WarehouseService facade and prints the
 * results; it contains no warehouse logic itself. Input and output streams
 * are passed in, so the menu can be unit-tested with prepared text instead
 * of a real keyboard.
 */
class ConsoleMenu {
public:
    /**
     * @param service  The facade to the warehouse
     * @param input    Where the user's answers are read from, e.g. std::cin
     * @param output   Where the menu is printed, e.g. std::cout
     * @param today    The date used as "today" (default: the computer's date)
     */
    ConsoleMenu(WarehouseService& service, std::istream& input, std::ostream& output,
                Date today = Date::today());

    /// @brief Shows the menu until the user chooses 0 or the input ends.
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
