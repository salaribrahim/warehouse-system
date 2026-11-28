#include <iostream>

#include "ConsoleMenu.h"
#include "WarehouseService.h"

int main() {
    // The facade holds the whole warehouse; low-stock alerts go to the screen
    WarehouseService warehouse(std::cout);

    // The menu talks only to the facade
    ConsoleMenu menu(warehouse, std::cin, std::cout);
    menu.run();
    return 0;
}
