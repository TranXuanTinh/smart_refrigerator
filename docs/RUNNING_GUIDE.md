# Setup & Running Guide — Smart Refrigerator Controller & HMI Simulator

Step-by-step instructions for setting up dependencies, building, running unit tests with code coverage, and launching the **Qt 5.15 / QML HMI Simulator** on **Ubuntu 24.04 LTS**.

---

## 1. System Requirements

| Component | Minimum Version | Notes |
|-----------|-----------------|-------|
| **Operating System** | Ubuntu 24.04 LTS (x86_64) | Any compatible Linux distro works |
| **Compiler** | GCC 13+ or Clang 16+ | Full C++17 support required |
| **Build System** | CMake 3.20+ | Required by root `CMakeLists.txt` |
| **Unit Testing** | GoogleTest & GoogleMock 1.14+ | Offline fallback builds from `/usr/src/googletest` |
| **Coverage (Optional)** | `lcov` 2.0+ / `gcov` | Used for `fridge_core` line/function coverage |
| **GUI Framework (HMI only)** | Qt 5.15 (Core, Quick, QuickControls2, Gui) | Not needed for headless Core & test builds |

---

## 2. Install Dependencies (Ubuntu 24.04)

### 2.1 Headless Core & Unit Tests (No GUI Required)

```bash
sudo apt update
sudo apt install -y \
    build-essential \
    cmake \
    libgtest-dev \
    libgmock-dev \
    lcov
```

> **Note:** If `libgmock-dev` is not installed, `tests/CMakeLists.txt` automatically detects and compiles GoogleTest + GoogleMock offline from `/usr/src/googletest/CMakeLists.txt`. If neither is present, CMake falls back to downloading v1.14.0 via `FetchContent`.

### 2.2 Qt 5.15 / QML HMI Simulator

```bash
sudo apt install -y \
    qtbase5-dev \
    qtdeclarative5-dev \
    qtquickcontrols2-5-dev \
    qml-module-qtquick2 \
    qml-module-qtquick-window2 \
    qml-module-qtquick-controls2 \
    qml-module-qtquick-layouts
```

### 2.3 Verify Installed Tools

```bash
cmake --version
g++ --version | head -n 1
qmake --version
lcov --version
```

> **Custom Qt 5 Installation (Qt Online Installer):** If you installed Qt 5 under `~/Qt/5.15.x/gcc_64` instead of Ubuntu system packages, pass `-DCMAKE_PREFIX_PATH=$HOME/Qt/5.15.x/gcc_64` when running `cmake -S . -B build-full ...`.

---

## 3. CMake Build Options

All commands below should be run from the project root directory (`smart_refrigerator/`):

```bash
cd /media/tinhtran/01D85BC599D1D460/FreeLancer/smart_refrigerator
```

| CMake Option | Default | Description |
|--------------|---------|-------------|
| `BUILD_HMI` | `ON` | Build `fridge_viewmodels` and the `smart_fridge_hmi` Qt 5.15 executable |
| `BUILD_TESTS` | `ON` | Build `fridge_core_tests` (GTest/GMock, zero Qt dependencies) |
| `ENABLE_COVERAGE` | `OFF` | Compile with `--coverage -O0 -g` for `gcov`/`lcov` reporting |

---

## 4. Build & Run Mode 1: Headless Core + Unit Tests (Zero Qt)

Use this mode on embedded CI runners or environments without Qt/GUI packages.

### 4.1 Configure, Build, and Run All Tests

```bash
cmake -S . -B build-headless \
    -DBUILD_HMI=OFF \
    -DBUILD_TESTS=ON \
    -DENABLE_COVERAGE=ON

cmake --build build-headless -j$(nproc)
ctest --test-dir build-headless --output-on-failure -V
```

Expected result: **0 compiler warnings** and **25/25 tests passed (100%)**.

### 4.2 Run Specific Test Suites or Cases

Run the test binary directly with Google Test filters:

```bash
# Run only HSM state machine tests
./build-headless/tests/fridge_core_tests --gtest_filter="RefrigeratorHsmTest.*"

# Run only anti-short-cycle safety verification
./build-headless/tests/fridge_core_tests --gtest_filter="*AntiShortCycle*"

# Run only NTC conversion tests
./build-headless/tests/fridge_core_tests --gtest_filter="NtcConverterTest.*"

# List all registered tests without executing them
./build-headless/tests/fridge_core_tests --gtest_list_tests
```

---

## 5. Generate Code Coverage Report (`fridge_core`)

Run after executing `ctest` on `build-headless`:

```bash
# Capture coverage strictly for fridge_core
lcov --capture \
    --directory build-headless/src/core \
    --output-file build-headless/coverage.info \
    --ignore-errors mismatch,unused

lcov --extract build-headless/coverage.info \
    '*/smart_refrigerator/src/core/*' \
    --output-file build-headless/core_coverage.info \
    --ignore-errors unused

# Print summary to terminal (target: >= 85% line coverage)
lcov --summary build-headless/core_coverage.info

# Generate browsable HTML report
genhtml build-headless/core_coverage.info \
    --output-directory build-headless/coverage_html
```

Open `build-headless/coverage_html/index.html` in a browser to inspect line-by-line coverage.

> **Before re-running coverage after editing code**, delete stale `.gcda` files to avoid checksum mismatch errors:
> ```bash
> find build-headless -name '*.gcda' -delete
> ```

---

## 6. Build & Run Mode 2: Full Qt 5.15 / QML HMI Simulator

### 6.1 Configure & Build

```bash
cmake -S . -B build-full \
    -DBUILD_HMI=ON \
    -DBUILD_TESTS=ON

cmake --build build-full -j$(nproc)
ctest --test-dir build-full --output-on-failure
```

*(If using a custom Qt 5 path, append `-DCMAKE_PREFIX_PATH=$HOME/Qt/5.15.x/gcc_64` to the configure command.)*

### 6.2 Launch the Desktop GUI Simulator

```bash
./build-full/src/app/smart_fridge_hmi
```

- Press **`Esc`** (or close the window) to exit cleanly.

### 6.3 Headless / CI Smoke Test (No Display Server)

To verify QML loading and application startup in a headless terminal, SSH session, or CI pipeline, force Qt's `offscreen` platform and software renderer:

```bash
QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software timeout 3 ./build-full/src/app/smart_fridge_hmi
```

- Expected console output: `Smart Refrigerator Controller & HMI Simulator started.` with no QML errors.
- `timeout 3` exits with status code `124` (expected when terminated after 3 seconds).

---

## 7. Interactive Simulator Verification Scenarios

Use the right-hand **Environment & Fault Simulator** panel and bottom mode bar to exercise every embedded requirement:

| Scenario | Steps in Simulator | Expected Behavior |
|----------|--------------------|-------------------|
| **Normal Cooling & Hysteresis** | Start at default `24.0 °C` ambient (Time Scale `10x–30x`). | Fridge cools from `6.0 °C` toward `4.0 °C ± 1.0 °C`; Freezer cools from `-14.0 °C` toward `-18.0 °C ± 1.5 °C`. Compressor and Evap Fan turn ON/OFF cleanly with deadband holding. |
| **Compressor Anti-Short-Cycle (`300 s`)** | Watch **Actuators & Protection Timers** right after Compressor turns OFF; try increasing ambient or clicking **Super Freeze**. | `Anti-Short-Cycle` counts down from `300 s` (`BLOCKED` if cooling is demanded). Compressor stays OFF until countdown reaches `READY`. |
| **Door-Open Alarm (`60 s`)** | Click **DOOR IS CLOSED — Click to Open** (set Time Scale to `10x` to speed up). | Evap Fan pauses **immediately**; Door Monitor shows `Open (Grace)`. After `60 s` virtual time, state changes to `ALARM: Door Open`, Alarm Buzzer pill lights red, and the top Fault Banner appears. Closing the door silences the buzzer and restores the fan. |
| **Eco Mode** | Click **ECO MODE** on the bottom bar. | Active setpoints shift to Fridge `6.0 °C` and Freezer `-16.0 °C` with wider hysteresis bands; top accent bar turns green. |
| **Super Freeze** | Click **SUPER FREEZE** on the bottom bar. | Compressor runs continuously toward `-24.0 °C` freezer safety floor. At Time Scale `120x`, automatic `6 h` timeout returns to the previously active mode (`Normal` or `Eco`). |
| **Defrost Cycle** | Click **FORCE DEFROST** (or wait for `8 h` accumulated compressor runtime). | Compressor & Fan shut OFF, **Defrost Heater** turns ON (`Defrost Heating`). Stops at `Evap >= +8.0 °C` (or `30 min` timeout), enters `5 min` `Defrost Drip` (all actuators OFF), then resets runtime counter and resumes cooling. |
| **Critical NTC Fault (`FaultSafeMode`)** | Under **Fridge NTC (PA0)** or **Freezer NTC (PA1)**, click **Open** or **Short**. | After 3 debounced samples (~300 ms), DTC appears in the top banner (`ADC 4095` or `ADC 0`), HSM enters `Fault Safe (OFF)` with heater forced OFF, and alternates limp-home duty (`30 min OFF / 15 min ON`, honoring anti-short-cycle). Click **OK** or **Clear All Injected Faults** to recover. |
| **Evaporator NTC Fault (Degraded)** | Under **Evaporator NTC (PA2)**, click **Open** or **Short**, then click **FORCE DEFROST**. | Warning DTC `DTC_05`/`DTC_06` is logged, but system stays `Operational` (does **not** enter `FaultSafeMode`). Defrost safely terminates via the `30 min` backup timer. |

---

## 8. Troubleshooting

| Issue | Cause | Fix |
|-------|-------|-----|
| `Could not find a package configuration file provided by "Qt5"` | Qt 5 development packages missing or not on `CMAKE_PREFIX_PATH` | Run `sudo apt install qtbase5-dev qtdeclarative5-dev qtquickcontrols2-5-dev` or pass `-DCMAKE_PREFIX_PATH=/path/to/qt5`. |
| `module "QtQuick.Controls" is not installed` (or `Layouts` / `Window`) | Runtime QML modules missing | Install `qml-module-qtquick2 qml-module-qtquick-window2 qml-module-qtquick-controls2 qml-module-qtquick-layouts`. |
| `Failed to create OpenGL context for format QSurfaceFormat` (Aborted) | Running on `offscreen` or VM/SSH without GPU OpenGL | Launch with `QT_QUICK_BACKEND=software ./build-full/src/app/smart_fridge_hmi` (and `QT_QPA_PLATFORM=offscreen` for headless runs). |
| Window fails to start under Wayland | Missing Wayland plugin or compositor mismatch | Force X11/XCB backend: `QT_QPA_PLATFORM=xcb ./build-full/src/app/smart_fridge_hmi`. |
| `Could not find GTest::gmock` | Ubuntu `libgtest-dev` does not export `GTest::gmock` target | Already handled automatically via `/usr/src/googletest`, or run `sudo apt install libgmock-dev`. |
| `libgcov profiling error: overwriting an existing profile data with a different checksum` | Stale `.gcda` file left from an earlier build before source edits | Delete stale data: `find build-headless -name '*.gcda' -delete` and re-run `ctest`. |
| Clean rebuild needed after changing CMake options | Cached build directory variables | Remove the build directory (`rm -rf build-full build-headless`) and re-run `cmake -S . -B ...`. |

---

## 9. Related Documentation

- [README.md](../README.md) — Project overview and quick start
- [ARCHITECTURE.md](ARCHITECTURE.md) — FR/NFR specifications, MCU I/O table, layered diagram, and UML HSM diagram
- [REVIEW_CHECKLIST.md](REVIEW_CHECKLIST.md) — Git branching, Conventional Commits, and embedded review checklist
