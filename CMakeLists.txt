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
# Builds an HTML website from the documentation comments in the code:
#   cmake --build <build folder> --target docs
# The target only exists when Doxygen is installed; the normal build
# works without it.
find_package(Doxygen OPTIONAL_COMPONENTS dot)
if(DOXYGEN_FOUND)
    set(DOXYGEN_PROJECT_NAME "Warehouse System")
    set(DOXYGEN_PROJECT_BRIEF
        "C++ design patterns: Factory Method, Strategy, Observer, Command, Facade")
    set(DOXYGEN_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/docs)
    set(DOXYGEN_USE_MDFILE_AS_MAINPAGE ${CMAKE_CURRENT_SOURCE_DIR}/README.md)
    set(DOXYGEN_EXTRACT_ALL YES)
    set(DOXYGEN_GENERATE_TREEVIEW YES)
    set(DOXYGEN_WARN_IF_UNDOCUMENTED NO)
    if(TARGET Doxygen::dot)
        # Graphviz is installed: draw class diagrams
        set(DOXYGEN_HAVE_DOT YES)
        set(DOXYGEN_CLASS_GRAPH YES)
        set(DOXYGEN_COLLABORATION_GRAPH YES)
        set(DOXYGEN_UML_LOOK YES)
    endif()
    doxygen_add_docs(docs
        ${CMAKE_CURRENT_SOURCE_DIR}/README.md
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        COMMENT "Generating documentation with Doxygen")
else()
    message(STATUS "Doxygen not found: the 'docs' target is not available")
endif()
