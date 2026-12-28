# Smart Refrigerator Controller & HMI Simulator

A layered **C++17** embedded appliance controller and **Qt/QML MVVM Simulator** demonstrating industry-standard practices inspired by Bosch/BSH & QP Framework architectures:

- **Zero-Qt Core (`fridge_core`)**: Pure C++17 HAL interfaces (Dependency Injection), QP-style `ActiveObject` & bounded `EventQueue`, cooperative `TimerService`, `NtcConverter`, debounced `FaultManager`, and `RefrigeratorHsm`.
- **Thermal Simulation Services (`fridge_services`)**: Pure C++17 1st-order compartment thermal model, runtime-adjustable `ScaledClock` (`1x–120x`), and fault injection adapter.
- **Automated Unit Tests (`fridge_core_tests`)**: Headless Google Test & Google Mock suite verifying NTC curves, BSW concurrency, compressor anti-short-cycle interlocks, defrost cycles, door alarms, and `FaultSafeMode`.
- **MVVM HMI Simulator (`smart_fridge_hmi`)**: Dark-themed QML dashboard adapted from `HMI_QT_Embedded`, targeting **Qt 5.15** (`QtQuick 2.15` / `QtQuick.Controls 2.15`).

See [docs/RUNNING_GUIDE.md](docs/RUNNING_GUIDE.md) for detailed setup, build, coverage, and troubleshooting instructions, [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for FR/NFR specifications, MCU I/O mapping, and the UML HSM diagram, and [docs/REVIEW_CHECKLIST.md](docs/REVIEW_CHECKLIST.md) for Git workflow and code review guidelines.

---

## Prerequisites (Ubuntu 24.04 LTS)

### Headless Core & Unit Tests (No GUI Required)
```bash
sudo apt update
sudo apt install -y build-essential cmake libgtest-dev libgmock-dev lcov
```
*(Note: If `libgmock-dev` is not installed, `tests/CMakeLists.txt` automatically builds GoogleMock from `/usr/src/googletest` if present.)*

### Optional HMI Simulator (Qt 5.15)
```bash
sudo apt install -y qtbase5-dev qtdeclarative5-dev qtquickcontrols2-5-dev qml-module-qtquick2 qml-module-qtquick-window2 qml-module-qtquick-controls2 qml-module-qtquick-layouts
```

---

## Build & Run

### 1. Headless Core + Unit Tests (Zero Qt)
```bash
cmake -S . -B build-headless -DBUILD_HMI=OFF -DBUILD_TESTS=ON -DENABLE_COVERAGE=ON
cmake --build build-headless -j$(nproc)
ctest --test-dir build-headless --output-on-failure -V
```

### 2. Code Coverage Report (`fridge_core`)
```bash
lcov --capture --directory build-headless/src/core --output-file build-headless/coverage.info --ignore-errors mismatch
lcov --extract build-headless/coverage.info '*/smart_refrigerator/src/core/*' --output-file build-headless/core_coverage.info
lcov --summary build-headless/core_coverage.info
genhtml build-headless/core_coverage.info --output-directory build-headless/coverage_html
```

### 3. Full Qt 5 / QML HMI Simulator Build & Launch
```bash
cmake -S . -B build-full -DBUILD_HMI=ON -DBUILD_TESTS=ON
cmake --build build-full -j$(nproc)
./build-full/src/app/smart_fridge_hmi
```

For headless CI smoke testing:
```bash
QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software timeout 3 ./build-full/src/app/smart_fridge_hmi
```

---

## Simulator Walkthrough

- **Ambient Temperature (`10–45 °C`)**: Increase ambient temperature to raise heat leak and trigger compressor cooling faster.
- **Simulation Time Scale (`1x–120x`)**: Speed up virtual time to observe the `300 s` anti-short-cycle countdown, `60 s` door-open alarm, `8 h` auto-defrost, and `FaultSafeMode` limp-home duty cycle in seconds.
- **Door Toggle**: Opening the door immediately pauses the evaporator fan and starts the `60 s` alarm buzzer countdown.
- **NTC Fault Injection**:
  - Inject **Open** or **Short** on **Fridge (PA0)** or **Freezer (PA1)** to trigger debounced DTCs and enter `FaultSafeMode`.
  - Inject **Open** or **Short** on **Evaporator (PA2)** to verify degraded operation (warning DTC logged, defrost falls back to the `30 min` backup timer).
- **Mode Bar**: Switch between **Normal Cooling**, **Eco Mode**, **Super Freeze**, and **Force Defrost**.
- Press **Esc** to exit.
