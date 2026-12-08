# AUTOSAR Classic example: Seat Heater

This project is a small but complete **AUTOSAR Classic Platform** example for practising and demonstrating SWC testing. It contains:

- **6 software components** that talk over **Sender/Receiver** and **Client/Server** ports
- an **ARXML model** for **AUTOSAR R26-11** (`AUTOSAR_00055.xsd`): data types, port interfaces, SWC types with internal behaviour, a composition and a system
- **C implementations** that use only the RTE API, with hand-written contract-phase RTE headers
- **host tests**:
  - unit tests per SWC (Unity with CMock-style hand stubs)
  - integration tests that run the whole composition on a virtual RTE with a thermal seat model
  - model checks: ARXML schema validation, and a consistency check between the ARXML and the RTE headers

## The system

A driver seat heater. A push button cycles the heating level: OFF → LOW → MEDIUM → HIGH → OFF. A closed-loop controller holds the seat at the target temperature for the selected level, and it protects the seat against:

- over-temperature
- sensor faults
- sensor communication timeouts
- low battery voltage

```mermaid
flowchart LR
  subgraph SeatHeaterComposition
    HMI[SeatHeaterHmi<br/><i>Application</i>]
    SENS[SeatTempSensor<br/><i>SensorActuator</i>]
    CTRL[SeatHeaterCtrl<br/><i>Application</i>]
    CFG[HeaterConfigMgr<br/><i>Application</i>]
    ACT[SeatHeaterActuator<br/><i>SensorActuator</i>]
    IO[IoHwAb_SeatHeater<br/><i>EcuAbstraction</i>]

    HMI -- "HeatingRequest_I (S/R)" --> CTRL
    CTRL -- "HeaterStatus_I (S/R)" --> HMI
    SENS -- "SeatTemperature_I (S/R)" --> CTRL
    CTRL -- "HeaterDutyCycle_I (S/R)" --> ACT
    CTRL -. "HeaterConfig_I.GetConfig (C/S)" .-> CFG
    HMI -. "IoHwAb_Dio_I.ReadDio (C/S)" .-> IO
    SENS -. "IoHwAb_Adc_I.ReadAdc (C/S)" .-> IO
    ACT -. "IoHwAb_Pwm_I.SetPwmDuty (C/S)" .-> IO
  end
  VS((RP_VehicleState)) -- "VehicleState_I (S/R)" --> CTRL
  DIAG((PP_HeaterDiagnostics)) -. "GetFaultStatus / ClearFaults (C/S)" .-> CTRL
  CFGP((PP_HeaterConfig)) -. "GetConfig / SetConfig (C/S)" .-> CFG
```

Solid arrows are sender/receiver connections, pointing from sender to receiver. Dashed arrows are client/server connections, pointing from client to server. The round nodes are ports of the outer composition, reached through delegation connectors. In a real ECU, `VehicleState` comes from COM and the diagnostic and config ports are used by a Dcm.

| SWC | Kind | Runnables (trigger) | Responsibility |
|---|---|---|---|
| `SeatHeaterHmi` | Application | `_Init` (init), `_Run10ms` (timing) | Debounces the button (3 samples), cycles the level, falls back to OFF when the controller reports FAULT or INHIBITED |
| `SeatTempSensor` | SensorActuator | `_Init`, `_Run100ms` (timing) | Converts ADC counts to 0.1 °C; detects short and open circuits and failed ADC reads, each debounced over 3 samples |
| `SeatHeaterCtrl` | Application | `_Init`, `_Run100ms` (timing), `_GetFaultStatus` and `_ClearFaults` (operation invoked) | PI controller, state machine (OFF / ACTIVE / INHIBITED / FAULT), fault latching, comfort step-down from MEDIUM or HIGH to LOW after `MaxHighLevelTime` |
| `HeaterConfigMgr` | Application | `_Init`, `_GetConfig` and `_SetConfig` (operation invoked) | Owns the calibration (an NvM stand-in); `SetConfig` rejects implausible values with `E_INVALID_PARAM` |
| `SeatHeaterActuator` | SensorActuator | `_Init`, `_OnDutyReceived` (data received) | Clamps the duty cycle (invalid → 0 %); soft start of at most +20 % per update |
| `IoHwAb_SeatHeater` | EcuAbstraction | `_ReadAdc`, `_SetPwmDuty`, `_ReadDio` (operation invoked) | Hardware access; on the host it is backed by a simulation (`IoHwAb_SeatHeater_Sim.h`) |

### Controller state machine (`SeatHeaterCtrl_Run100ms`)

```mermaid
stateDiagram-v2
  [*] --> OFF
  OFF --> ACTIVE: request > OFF
  ACTIVE --> OFF: request == OFF
  OFF --> INHIBITED: ignition off or voltage < MinBatteryVoltage
  ACTIVE --> INHIBITED: ignition off or voltage < MinBatteryVoltage
  INHIBITED --> OFF: ignition on and voltage ok
  OFF --> FAULT: fault latched
  ACTIVE --> FAULT: fault latched
  INHIBITED --> FAULT: fault latched
  FAULT --> OFF: ClearFaults accepted (no fault condition present)
  note right of FAULT
    duty = 0 %
    FAULT_OVERTEMP  (temp >= OverTempLimit)
    FAULT_SENSOR    (qualifier invalid or alive timeout)
    FAULT_CONFIG    (GetConfig failed)
  end note
```

Priority: FAULT > INHIBITED > OFF > ACTIVE. While the sensor still reports `QUALIFIER_INIT`, the state is ACTIVE with a duty cycle of 0 %.

### One 100 ms cycle

```mermaid
sequenceDiagram
  participant S as SeatTempSensor
  participant IO as IoHwAb_SeatHeater
  participant C as SeatHeaterCtrl
  participant CFG as HeaterConfigMgr
  participant A as SeatHeaterActuator
  S->>IO: Rte_Call_RP_TempAdc_ReadAdc(&adc)
  S->>C: Rte_Write_PP_SeatTemperature_SeatTemp({value, qualifier})
  C->>CFG: Rte_Call_RP_HeaterConfig_GetConfig(&cfg)
  Note over C: read request, vehicle state, temperature<br/>latch faults, run state machine and PI
  C->>A: Rte_Write_PP_HeaterDutyCycle_Duty(duty)
  Note over A: DataReceivedEvent
  A->>IO: Rte_Call_RP_HeaterPwm_SetPwmDuty(rampedDuty)
```

## Repository layout

```
arxml/                         ARXML model (AUTOSAR R26-11, AUTOSAR_00055.xsd)
  SeatHeater_DataTypes.arxml     base types, units, compu methods, data constraints,
                                 implementation data types, init-value constants
  SeatHeater_PortInterfaces.arxml  5 S/R + 5 C/S interfaces (with application errors)
  Swc_<Swc>.arxml                one file per SWC type: ports and com specs,
                                 internal behaviour, implementation
  SeatHeater_Composition.arxml   composition, assembly and delegation connectors, system
include/
  Std_Types.h, Platform_Types.h, Rte.h   minimal AUTOSAR base headers
  Rte_Type.h                     data types (what an RTE generator would emit)
  rte/Rte_<Swc>.h                per-SWC RTE API (component-prefixed functions + short-name macros)
src/<Swc>/<Swc>.c                SWC implementations
test/
  stubs/Rte_Stub_<Swc>.[ch]      hand-written RTE stubs for unit tests
  unit/test_<Swc>.c              Unity unit test suite per SWC
  integration/VirtualRte.[ch]    host "RTE" connecting all SWCs + thermal seat model
  integration/test_SeatHeaterSystem.c   end-to-end scenarios
tools/
  validate_arxml.sh              well-formedness + schema validation
  check_rte_consistency.py       ARXML <-> RTE headers / Rte_Type.h consistency check
```

## Building and testing

You need CMake ≥ 3.20, a C99 compiler and Python 3. CMake fetches Unity v2.6.1 automatically.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure      # everything
ctest --test-dir build -L unit                  # unit tests only
ctest --test-dir build -L integration
ctest --test-dir build -L model                 # ARXML checks
```

Options:

- `-DSEATHEATER_COVERAGE=ON` builds with gcov instrumentation (then run e.g. `gcovr -r . build`).
- `-DSEATHEATER_WERROR=OFF` stops treating warnings as errors.

### ARXML schema validation

`tools/validate_arxml.sh` always checks that the files are well-formed. For full schema validation it needs one of these:

```sh
# a) the official XSD (download it from autosar.org; it is not redistributed here)
AUTOSAR_XSD=/path/to/AUTOSAR_00055.xsd tools/validate_arxml.sh

# b) the schema-aware autosar-data library (it validates element structure and
#    order, and resolves references)
python3 -m venv .venv && .venv/bin/pip install autosar-data
PYTHON=.venv/bin/python tools/validate_arxml.sh
```

If neither is available, CTest reports `model.ArxmlValidation` as skipped. To include the schema check in CTest, set the variables before configuring, for example `PYTHON=.venv/bin/python ctest …`.

## How ARXML maps to C

| ARXML | C |
|---|---|
| `IMPLEMENTATION-DATA-TYPE` `HeaterConfig_T` (STRUCTURE) | `typedef struct {...} HeaterConfig_T;` in `Rte_Type.h` |
| `COMPU-METHOD` TEXTTABLE `COMPU-SCALE/SYMBOL` `HEATER_STATE_FAULT` = 3 | `#define HEATER_STATE_FAULT ((HeaterState_T)3U)` |
| `COMPU-METHOD` BITFIELD_TEXTTABLE `FAULT_SENSOR`, mask 0x02 | `#define FAULT_SENSOR_BflMask ((HeaterFaultFlags_T)0x02U)` |
| `APPLICATION-ERROR` `E_INVALID_PARAM` (2) of `HeaterConfig_I` | `RTE_E_HeaterConfig_I_E_INVALID_PARAM` |
| `RUNNABLE-ENTITY` with `SYMBOL` `SeatHeaterCtrl_Run100ms` | `void SeatHeaterCtrl_Run100ms(void);` |
| `DATA-READ-ACCESS` on `RP_SeatTemperature/SeatTemp` | `Rte_Read_RP_SeatTemperature_SeatTemp(&t)` |
| `DATA-WRITE-ACCESS` on `PP_HeaterDutyCycle/Duty` | `Rte_Write_PP_HeaterDutyCycle_Duty(d)` |
| `SYNCHRONOUS-SERVER-CALL-POINT` on `RP_HeaterConfig/GetConfig` | `Rte_Call_RP_HeaterConfig_GetConfig(&cfg)` |
| `OPERATION-INVOKED-EVENT` → `SeatHeaterCtrl_ClearFaults` | `Std_ReturnType SeatHeaterCtrl_ClearFaults(void);` |
| `NONQUEUED-RECEIVER-COM-SPEC` `ALIVE-TIMEOUT` 0.5 | `Rte_Read_…` returns `RTE_E_MAX_AGE_EXCEEDED` when the data is older than 0.5 s |

`tools/check_rte_consistency.py` checks this mapping automatically, in both directions. A header API with no access point in the ARXML is an error, and so is an access point with no API in the header.

The headers mimic a generated RTE: each API is a real, component-prefixed function, such as `Rte_Read_SeatHeaterCtrl_RP_SeatTemperature_SeatTemp`, and the SWC code calls the short name through a macro. This means:

- in **unit tests**, a stub file provides the prefixed functions for exactly one SWC;
- in **integration tests**, `VirtualRte.c` provides them for all SWCs at once, without name clashes.

## Test approach

| Level | What it covers | Technique |
|---|---|---|
| Unit | Each SWC in isolation: boundary values from the DataConstrs, debouncing, PI saturation and anti-windup, fault latching and clearing, propagation of C/S errors, init values | The stub injects values and return codes, and captures writes and calls |
| Integration | The whole composition over minutes of simulated time: heat-up to the target, soft start, comfort step-down, open-circuit sensor, alive timeout, over-temperature, ignition off and undervoltage, runtime config change | `VirtualRte` with 10 ms scheduling and a first-order thermal model of the seat |
| Model | The ARXML follows the schema; the ARXML, headers and data types agree | `validate_arxml.sh`, `check_rte_consistency.py` |

Ideas for extending the example:

- add an NvM client to `HeaterConfigMgr`
- add a mode switch port (e.g. `BswM` ECU state)
- add a `DiagClient` SWC that consumes `HeaterDiagnostics_I`
- generate a real RTE from the ARXML with a commercial or open-source tool, and run the same unit tests against it
