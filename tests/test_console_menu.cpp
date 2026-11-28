#include <gtest/gtest.h>

#include <sstream>
#include <string>

#include "ConsoleMenu.h"
#include "WarehouseService.h"

namespace {

// Runs the menu with the given typed lines and returns everything it printed
std::string runMenu(const std::string& typed) {
    std::ostringstream output;
    WarehouseService service(output);
    std::istringstream input(typed);
    ConsoleMenu menu(service, input, output, Date(2026, 11, 28));
    menu.run();
    return output.str();
}

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

}  // namespace

TEST(ConsoleMenuTest, ExitsWithZero) {
    const std::string out = runMenu("0\n");
    EXPECT_TRUE(contains(out, "WAREHOUSE SYSTEM"));
    EXPECT_TRUE(contains(out, "Goodbye!"));
}

TEST(ConsoleMenuTest, StopsCleanlyWhenInputEnds) {
    EXPECT_TRUE(contains(runMenu(""), "Input ended"));
}

TEST(ConsoleMenuTest, AsksAgainAfterInvalidChoice) {
    const std::string out = runMenu("abc\n42\n0\n");
    EXPECT_TRUE(contains(out, "Please enter a whole number from 0 to 8."));
    EXPECT_TRUE(contains(out, "Goodbye!"));
}

TEST(ConsoleMenuTest, LoadsAndShowsSampleData) {
    const std::string out = runMenu("8\n6\n0\n");
    EXPECT_TRUE(contains(out, "Loaded 12 sample products"));
    EXPECT_TRUE(contains(out, "Washing machine"));
    EXPECT_TRUE(contains(out, "expires 2026-12-18"));  // milk batch received 6 days ago
}

TEST(ConsoleMenuTest, AddsReceivesAndShipsAProduct) {
    // add a Standard "Desk" with minimum 2, receive 5 today, ship 4
    const std::string out = runMenu("1\n1\nDesk\n2\n2\n1\n5\n\n\n3\n1\n4\n0\n");
    EXPECT_TRUE(contains(out, "Added product #1: Desk [Standard]"));
    EXPECT_TRUE(contains(out, "Received 5 x Desk. Stock is now 5."));
    EXPECT_TRUE(contains(out, "Shipped 4 x Desk"));
    EXPECT_TRUE(contains(out, "LOW STOCK: Desk has 1 left (minimum 2)"));
}

TEST(ConsoleMenuTest, UndoTellsWhatWasUndone) {
    const std::string out = runMenu("5\n8\n3\n3\n10\n5\n0\n");
    EXPECT_TRUE(contains(out, "Nothing to undo."));
    EXPECT_TRUE(contains(out, "Undone: Ship 10 x Milk"));
}

TEST(ConsoleMenuTest, ShowsErrorsWithoutStopping) {
    // ship from a product that does not exist, then exit normally
    const std::string out = runMenu("3\n99\n0\n");
    EXPECT_TRUE(contains(out, "Error: No product with id 99"));
    EXPECT_TRUE(contains(out, "Goodbye!"));
}

TEST(ConsoleMenuTest, ChangesThePickingRule) {
    const std::string out = runMenu("4\n3\n0\n");
    EXPECT_TRUE(contains(out, "Picking rule is now FEFO (first expired first)."));
}
