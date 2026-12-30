# Freight Rates & Surcharge Calculator

A cross-platform C++17 / Qt 6 desktop application for calculating LTL and air-cartage freight quotes, fuel surcharges, accessorial fees, and site wait-time billing using external JSON customer tariffs.

![Quote Calculator](docs/calculator.png)

## Key Features
* **Data-Driven JSON Tariff Engine:** Loads customer rate sheets dynamically from external `.json` file (`QJsonDocument`), allowing rate updates or new customer onboarding without recompiling C++.
* **Authentic LTL & Cartage Rating Logic:**
    * Weight-bracket CWT (per-100-lb/centum-weight) lookup with automatic **Deficit Weight** ("as-weight") crossover detection.
    * Minimum charge (`Mini`) and maximum ceiling (`Cap`) enforcement with penny-exact cent rounding.
    * Fuel surcharge applied strictly to base freight charge, with accessorials and wait time billed on top.
    * Support for both flat-fee accessorials (`Lift Gate`, `Residential`, `Hazmat`) and per-pound minimum rules (`Inside Delivery`).
    * Site wait-time billing rounded to the nearest 15-minute increment after customer-specific free grace periods.
* **Built-In Rate Editor & Live Reload:** Edit fuel percentages and zone rate matrices directly inside the **Manage Rates** tab and persist changes back to JSON.
* **Dispatcher Clipboard Export:** One-click formatted quote receipt generation via `QClipboard`.
* **Automated Unit Tests:** Verified with `Qt6::Test` covering boundary clamping, deficit-weight crossovers, wait-time rounding, and JSON file round-trip persistence.

![Manage Rates](docs/rate_editor.png)

## Architecture
* **`FreightTypes.h` / `FreightEngine.cpp`:** Pure C++ pricing engine decoupled from Qt Widgets for deterministic calculation and unit testing.
* **`TariffLoader.cpp`:** Serialization and deserialization layer mapping JSON customer configurations into C++ structs.
* **`MainWindow.cpp`:** Multi-tab Qt Widgets UI (`QTabWidget`, `QFormLayout`, `QTableWidget`) using RAII `QSignalBlocker` scopes for flicker-free dynamic form updates.
* **`Tests/test_freight.cpp`:** Standalone `Qt6::Test` executable validating edge cases and temporary-directory JSON I/O.

## Building from Source
Requires **CMake 3.16+**, a **C++17 compiler** (MinGW GCC / MSVC / Clang), and **Qt 6 (`Widgets`, `Test`)**.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Run the unit test suite:
```bash
./build/FreightTests
```

## License
This project's source code is licensed under the MIT License.
*Built with [Qt 6](https://qt.io), dynamically linked under the LGPLv3.*