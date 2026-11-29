# Warehouse System

[![Build and Test](https://github.com/salaribrahim/warehouse-system/actions/workflows/build.yml/badge.svg)](https://github.com/salaribrahim/warehouse-system/actions/workflows/build.yml)

A console warehouse inventory system in C++17, built for the **Production Software
Engineering** course to show the use of design patterns, CMake, Git and unit testing.

**Author:** Salar Sabah Ibrahim (Neptun: SVM5WP)

## What the program does

- Stores products in **6 categories**: Standard, Perishable, Fragile, Frozen, Hazardous, Bulky
- **Receives** stock in batches (delivery date, and an expiry date for perishable goods)
- **Ships** stock using a chosen picking rule: **FIFO**, **LIFO** or **FEFO**
- Warns when a product falls **below its minimum stock** or runs out
- **Undoes** the last receive or shipment
- Shows the inventory, the history of stock changes, and can load **sample data** for a demo

```
====== WAREHOUSE SYSTEM ======
 1) Add product
 2) Receive stock
 3) Ship stock
 4) Change picking rule   [now: FIFO (oldest first)]
 5) Undo last action
 6) Show inventory
 7) Show change history
 8) Load sample data
 0) Exit
```

## Design patterns

| Pattern | GoF group | Where | Problem it solves |
|---|---|---|---|
| **Factory Method** | Creational | `ProductFactory.h` | Each category has its own factory; new categories are added without changing existing code |
| **Strategy** | Behavioral | `PickingStrategy.h` | FIFO, LIFO and FEFO are interchangeable classes, switchable at runtime |
| **Observer** | Behavioral | `StockObserver.h`, `Inventory.h` | The inventory announces stock changes; `LowStockAlert` and `StockChangeLog` react |
| **Command** | Behavioral | `Command.h` | Receive and ship are objects with `execute()` and `undo()`; `CommandHistory` makes undo possible |
| **Facade** | Structural | `WarehouseService.h` | One simple interface in front of factories, inventory, strategies, observers and history |

### Design principles in the code

- **Single responsibility:** e.g. `Date` only handles dates, `ConsoleMenu` only handles input and output
- **Open-closed:** new categories, picking rules and observers are new classes; old code is unchanged
- **Liskov substitution:** `FrozenProduct` extends `PerishableProduct` and works wherever a perishable product is expected
- **Interface segregation:** small interfaces (`StockObserver` has one function, `PickingStrategy` two)
- **Dependency inversion:** `Inventory` depends on the `PickingStrategy` and `StockObserver` abstractions, not on concrete classes
- **Composition over inheritance:** `Inventory` *has* a strategy and observers
- **Hollywood principle:** observers never ask; the inventory calls them
- **Least knowledge:** the menu only talks to the `WarehouseService` facade

## Project structure

```
include/   header files: the classes and their documentation
src/       implementation files and main.cpp
tests/     GoogleTest unit tests (71 tests)
.github/   GitHub Actions workflow (build and test)
```

The code is split into two libraries and two programs:

- `warehouse_core`: all warehouse logic (no input/output)
- `warehouse_ui`: the console menu
- `warehouse_app`: the program
- `warehouse_tests`: the unit tests

## Building and running

Requirements: a C++17 compiler and CMake 3.24 or newer. GoogleTest is downloaded
automatically by CMake (`FetchContent`), so nothing else has to be installed.

**Visual Studio 2026:** open the project folder, wait for CMake to finish, then
*Build → Build All*.

**Command line:**

```
cmake -S . -B build
cmake --build build
```

Run the program and the tests (Visual Studio puts them in `out/build/x64-debug/`):

```
build/warehouse_app
build/warehouse_tests
```

or run the tests through CTest:

```
ctest --test-dir build --output-on-failure
```

## Tests

71 unit tests with **GoogleTest** cover every pattern: product creation and validation,
dates, the three picking rules, receiving and shipping, observers, undo, the facade
and the menu (the menu reads from a stream, so tests can "type" into it).

## Continuous integration

Every push is built and tested on a clean Windows machine by **GitHub Actions**
(`.github/workflows/build.yml`). The badge at the top shows the latest result.

## Documentation

The header files contain Doxygen comments, and the Doxygen settings are in the
`Doxyfile`. With Doxygen installed, run this in the project folder:

```
doxygen Doxyfile
```

or build the `docs` target through CMake:

```
cmake --build build --target docs
```

The HTML pages are written to `docs/html`. Open `docs/html/index.html` in a browser.

## Version control

Each feature was developed on its own branch (`feature/...`) and merged into `main`
with a merge commit, so the history shows one feature per branch:

```
git log --oneline --graph
```
