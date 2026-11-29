cmake_minimum_required(VERSION 3.24)
project(WarehouseSystem VERSION 1.0 LANGUAGES CXX)

# Use modern C++ (C++17)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------- Warehouse logic (library) ----------
# All the real logic lives here, separate from the console menu.
# Both the program and the tests use this library.
add_library(warehouse_core
    src/Command.cpp
    src/Date.cpp
    src/Inventory.cpp
    src/PickingStrategy.cpp
    src/Product.cpp
    src/ProductFactory.cpp
    src/StockObserver.cpp
    src/WarehouseService.cpp
)
target_include_directories(warehouse_core PUBLIC include)

# ---------- Console user interface (library) ----------
# The text menu. It only talks to the WarehouseService facade.
add_library(warehouse_ui
    src/ConsoleMenu.cpp
)
target_link_libraries(warehouse_ui PUBLIC warehouse_core)

# ---------- The program ----------
add_executable(warehouse_app src/main.cpp)
target_link_libraries(warehouse_app PRIVATE warehouse_ui)

# ---------- Unit tests (GoogleTest) ----------
# CMake downloads GoogleTest automatically the first time you build
include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)  # needed on Windows
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)            # we only need GoogleTest
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(warehouse_tests
    tests/test_sanity.cpp
    tests/test_product_factory.cpp
    tests/test_date.cpp
    tests/test_picking_strategy.cpp
    tests/test_inventory.cpp
    tests/test_stock_observer.cpp
    tests/test_command.cpp
    tests/test_warehouse_service.cpp
    tests/test_console_menu.cpp
)
target_link_libraries(warehouse_tests PRIVATE warehouse_ui GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(warehouse_tests)

# ---------- Documentation (Doxygen) ----------
# The Doxygen settings are in the Doxyfile in the project folder.
# Build the documentation with:
#   cmake --build <build folder> --target docs
# (or run "doxygen Doxyfile" in the project folder). The HTML pages are
# written to docs/html. The target only exists when Doxygen is installed;
# the normal build works without it.
find_package(Doxygen)
if(DOXYGEN_FOUND)
    add_custom_target(docs
        COMMAND Doxygen::doxygen ${CMAKE_CURRENT_SOURCE_DIR}/Doxyfile
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "Generating documentation with Doxygen"
        VERBATIM)
else()
    message(STATUS "Doxygen not found: the 'docs' target is not available")
endif()
