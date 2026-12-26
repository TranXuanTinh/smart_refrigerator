# Architecture & Design — Smart Refrigerator Controller & HMI Simulator

## 1. Functional & Non-Functional Requirements

### Functional Requirements (FR)

| ID | Requirement | Specification |
|----|-------------|---------------|
| **FR-01** | NTC Temperature Sensing | 12-bit ADC (`0–4095`, `3.3 V` Vref, `10 kΩ` pull-up, `10 kΩ @ 25 °C` NTC, `β = 3950 K`) converted via the Beta equation for Fridge, Freezer, and Evaporator Coil channels. |
| **FR-02** | Normal Cooling & Hysteresis | Fridge `2.0–8.0 °C` (default `4.0 °C ± 1.0 °C`); Freezer `-20.0 to -16.0 °C` (default `-18.0 °C ± 1.5 °C`). |
| **FR-03** | Compressor Anti-Short-Cycle | Enforces `T_min_off = 300 s` after every shutdown across all modes (including `FaultSafeMode`) and `T_min_on = 60 s` unless overridden by Defrost or FaultSafeOff. |
| **FR-04** | SuperFreeze / FastCool | Continuous cooling to `-24.0 °C` freezer safety floor with `6 h` automatic timeout restoring prior mode (`NormalCooling` or `EcoMode`). |
| **FR-05** | Eco Mode | Energy-saving targets: Fridge `6.0 °C ± 1.5 °C`, Freezer `-16.0 °C ± 2.0 °C`. |
| **FR-06** | Automatic Defrost Cycle | Triggered at `8 h` accumulated compressor runtime (or manual force). Heater ON until `T_evap >= +8.0 °C` or `30 min` backup safety timeout, followed by `5 min` drip pause, then runtime reset. |
| **FR-07** | Door-Open Alarm | `50 ms` reed-switch debounce, immediate evaporator fan cut-off when open, buzzer alarm after `60 s`. |
| **FR-08** | Diagnostics & Fault Safe Mode | 3-sample debounced NTC Short (`ADC <= 40`) / Open (`ADC >= 4055`) DTCs plus sustained Over-Temperature warnings (suppressed during defrost). Fridge/Freezer NTC faults trigger `FaultSafeMode` (`30 min OFF / 15 min ON` limp-home duty, heater OFF). Evaporator NTC fault keeps system operational using timer-only defrost termination. |
| **FR-09** | Qt5 / QML MVVM HMI Simulator | Displays live temperatures, raw ADC values, HSM state, actuator status, protection timers, and DTC banner with controls for ambient temperature, time scale, door toggle, mode selection, and NTC fault injection. |

### Non-Functional Requirements (NFR)

| ID | Category | Specification |
|----|----------|---------------|
| **NFR-01** | Zero-Qt Core Decoupling | `fridge_core` and `fridge_services` contain zero Qt headers or libraries; headless build with `-DBUILD_HMI=OFF`. |
| **NFR-02** | Memory & Warning Safety | C++17, RAII, bounded `EventQueue`, clean under `-Wall -Wextra -Wpedantic`. |
| **NFR-03** | Active Object Concurrency | Serialized Run-to-Completion (RTC) dispatch on a dedicated worker thread; immutable snapshots marshaled to Qt GUI thread via `Qt::QueuedConnection`. |
| **NFR-04** | Deterministic Testability | `ISensorHal`, `IActuatorHal`, and `IClock` injected via constructor DI for GTest/GMock tests without sleeping. |
| **NFR-05** | Appliance Safety | Anti-short-cycle gate, heater/compressor mutual exclusion, backup thermal timeout, debounced diagnostics, limp-home fallback. |

---

## 2. Simulated Hardware I/O Mapping Table

| Signal Name | Dir | MCU Pin / Channel | Electrical Interface | Raw Range | Scaling / Thresholds | Safe Default |
|-------------|-----|-------------------|----------------------|-----------|----------------------|--------------|
| `AIN_NTC_FRIDGE` | IN | `PA0` / `ADC1_IN0` | 12-bit ADC, `10 kΩ` pull-up + NTC | `0–4095` | `<= 40` Short, `>= 4055` Open (3 samples) | `FaultSafeMode` |
| `AIN_NTC_FREEZER` | IN | `PA1` / `ADC1_IN1` | Same divider | `0–4095` | `<= 40` Short, `>= 4055` Open (3 samples) | `FaultSafeMode` |
| `AIN_NTC_EVAP` | IN | `PA2` / `ADC1_IN2` | Same divider | `0–4095` | Defrost stop `>= +8.0 °C`; fault uses timer | `30 min` backup |
| `DIN_DOOR_REED` | IN | `PB0` / `GPIO_IN_PU` | Magnetic reed switch | `0 / 1` | `0` Closed, `1` Open (`50 ms` debounce) | `0` (Closed) |
| `DOUT_COMP_RLY` | OUT | `PC0` / `GPIO_OUT_PP` | Low-side driver → Relay | `0 / 1` | Interlocked by `T_min_off >= 300 s` | `0` (OFF) |
| `DOUT_EVAP_FAN` | OUT | `PC1` / `GPIO_OUT_PP` | MOSFET → BLDC/AC Fan | `0 / 1` | Forced `0` when door open or defrosting | `0` (OFF) |
| `DOUT_DEFROST_HTR` | OUT | `PC2` / `GPIO_OUT_PP` | Triac/Relay → Heater | `0 / 1` | Mutually exclusive with Compressor & Fan | `0` (OFF) |
| `DOUT_BUZZER` | OUT | `PC3` / `TIM3_CH1` | Piezo Buzzer | `0 / 1` | Active in `DoorOpenAlarm` (`> 60 s`) | `0` (OFF) |

---

## 3. Layered Architecture

```mermaid
graph TD
    subgraph View ["View Layer (QML)"]
        MainQML[Main.qml / Theme.qml / Panels]
    end
    subgraph VM ["ViewModel Layer (fridge_viewmodels — Qt5)"]
        RefVM[RefrigeratorViewModel]
        SimVM[SimulationControlViewModel]
        DiagVM[DiagnosticsViewModel]
    end
    subgraph Services ["Services Layer (fridge_services — Pure C++17)"]
        Plant[ThermalPlantSimulator]
        SimHal[SimulatedRefrigeratorHal]
        Clk[ScaledClock]
    end
    subgraph Core ["Core Library (fridge_core — Pure C++17, Zero Qt)"]
        HSM[RefrigeratorHsm]
        BSW[ActiveObject / EventQueue / TimerService / FaultManager / NtcConverter]
        HAL[ISensorHal / IActuatorHal / IClock]
    end

    MainQML --> RefVM
    MainQML --> SimVM
    MainQML --> DiagVM
    RefVM -->|post Event / Queued Snapshot| HSM
    DiagVM -->|Queued Snapshot| HSM
    SimVM --> Plant
    SimVM --> Clk
    HSM --> BSW
    BSW --> HAL
    SimHal -.->|implements| HAL
    SimHal <--> Plant
    Clk -.->|implements| HAL
```

---

## 4. UML Hierarchical State Machine (HSM)

```mermaid
stateDiagram-v2
    [*] --> RefrigeratorController

    state RefrigeratorController {
        [*] --> Operational

        state Operational {
            [*] --> CoolingActive

            state CoolingActive {
                [*] --> NormalCooling
                NormalCooling --> EcoMode : SetEcoMode
                EcoMode --> NormalCooling : SetNormalMode
                NormalCooling --> SuperFreeze : SetSuperFreezeMode
                EcoMode --> SuperFreeze : SetSuperFreezeMode
                SuperFreeze --> NormalCooling : SuperFreezeTimeout [prev=Normal]
                SuperFreeze --> EcoMode : SuperFreezeTimeout [prev=Eco]
            }

            CoolingActive --> DefrostCycle : runtime >= 8h / ForceDefrost

            state DefrostCycle {
                [*] --> DefrostHeating
                DefrostHeating --> DefrostDrip : T_evap >= 8C / DefrostMaxTimeout (30m)
                DefrostDrip --> [*] : DripDrainTimeout (5m) / resetRuntime
            }

            DefrostCycle --> CoolingActive : restore saved Normal/Eco
        }

        Operational --> FaultSafeMode : CriticalSensorFault (Fridge/Freezer NTC)

        state FaultSafeMode {
            [*] --> FaultSafeOff
            FaultSafeOff --> FaultSafeOn : SafeModeDutyTimeout [ASC OK]
            FaultSafeOn --> FaultSafeOff : SafeModeDutyTimeout
        }

        FaultSafeMode --> Operational : FaultsCleared

        --

        [*] --> DoorMonitor

        state DoorMonitor {
            [*] --> Closed
            Closed --> OpenGrace : DoorOpened (50ms debounce)
            OpenGrace --> Closed : DoorClosed
            OpenGrace --> OpenAlarm : DoorAlarmTimeout (60s)
            OpenAlarm --> Closed : DoorClosed
        }
    }
```

> **Evaporator NTC Fault Path:** When `AIN_NTC_EVAP` fails (`DTC_05`/`DTC_06`), `RefrigeratorHsm` remains in `Operational` mode and disables temperature-based defrost termination so `DefrostHeating` safely completes via the `30 min` `DefrostMaxTimeout` backup timer.
