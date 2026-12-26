# Git Workflow & Embedded Code Review Checklist

## 1. Branching Strategy (Trunk-Based / Short-Lived Feature Branches)

| Branch Pattern | Purpose | Protection Rules |
|----------------|---------|------------------|
| `main` | Releasable baseline | PR required, CI headless build + GTest pass + coverage gate |
| `feat/<scope>-<desc>` | New appliance feature (e.g., `feat/hsm-super-freeze`) | Branched from `main`, squash-merged after review |
| `fix/<scope>-<desc>` | Defect fix with regression test (e.g., `fix/bsw-asc-startup`) | Must include GTest reproducing the bug |
| `docs/<desc>` | Architecture, UML, or checklist updates | Peer review recommended |

## 2. Conventional Commits

Format: `<type>(<scope>): <imperative summary>`

Examples matching the phased implementation:
- `chore(cmake): scaffold modular C++17 project with optional HMI and tests`
- `feat(hal): define ISensorHal, IActuatorHal, and IClock DI interfaces`
- `feat(bsw): implement bounded EventQueue, ActiveObject, TimerService, and NtcConverter`
- `feat(bsw): add debounced FaultManager with critical vs warning DTC classification`
- `feat(app): implement RefrigeratorHsm with anti-short-cycle and defrost interlocks`
- `test(core): add GTest/GMock suite for NTC, BSW, faults, and HSM safety paths`
- `feat(hmi): integrate Qt MVVM ViewModels and QML dashboard simulator`
- `docs(arch): add FR/NFR specs, I/O mapping table, and UML HSM diagram`

## 3. Embedded C++17 Code Review Checklist

### Architecture & Decoupling
- [ ] Does `src/core` compile with **zero Qt includes or linkage** (`-DBUILD_HMI=OFF`)?
- [ ] Are hardware/time dependencies injected via abstract interfaces (`ISensorHal`, `IActuatorHal`, `IClock`)?
- [ ] Do QML files contain only presentation/binding logic with zero thermal or state-machine rules?

### Concurrency & Memory Safety
- [ ] Are all internal HSM mutations confined to `dispatch()` (Run-to-Completion on the Active Object thread)?
- [ ] Is `EventQueue` bounded with explicit overflow tracking (`droppedCount()`)?
- [ ] Are cross-thread UI callbacks invoked outside locks and marshaled with `Qt::QueuedConnection`?
- [ ] Are threads joined deterministically via RAII (`ActiveObject::~ActiveObject()`)?
- [ ] Zero raw owning pointers (`new`/`delete`) and zero warnings under `-Wall -Wextra -Wpedantic`?

### Appliance Functional Safety (IEC 60730 / BSH-Style)
- [ ] Does **every** compressor restart path pass through the anti-short-cycle gate (`T_min_off >= 300 s`)?
- [ ] Are defrost heater and compressor/fan mutually exclusive at the actuator output gate?
- [ ] Does `DefrostHeating` have a hardware-independent backup thermal timeout (`30 min`) if the evap NTC fails?
- [ ] Are NTC sensor faults debounced across multiple samples (no single-glitch trips)?
- [ ] Does `FaultSafeMode` force the defrost heater OFF and maintain food-safe limp-home duty cycling?
- [ ] Does opening the door immediately pause the evaporator fan and arm the `60 s` alarm buzzer?

### Testing & Verification
- [ ] Are all unit tests deterministic (using `FakeClock` — no `std::this_thread::sleep_for` for timing logic)?
- [ ] Do tests verify negative/boundary cases (ADC `40`/`41`/`4054`/`4055`, `299 s` vs `300 s`, `59 s` vs `60 s`)?
- [ ] Does `fridge_core` achieve ≥ 85% line coverage under `gcov`/`lcov`?
