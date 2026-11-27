# ERL-HUB — Post-Earthquake Multi-Agency Emergency Relief Logistics Hub

A menu-driven C++17 console simulation for the CIC-211 OOPS project assignment (Option 2).

## Features
- Relief inventory for ration kits, trauma medicine, clean water and thermal blankets.
- Registration of ground trucks, helicopters, amphibious boats and hybrid medical units.
- Volume-based and emergency medical supply allocation.
- Payload/fuel validation and route evaluation with damaged-corridor handling.
- Mission priority queue that holds multiple pending missions and dispatches higher medical priority first (shorter distance breaks ties).
- Duplicate cargo identity checks when adding cargo to a vehicle manifest.
- Binary incident history and manifest audit persistence.
- Deep-copy dynamic cargo manifests and overloaded operators.

## Build

### Windows (MinGW g++)
Open a terminal in the `ERL-HUB` folder and run:

```bash
g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/main.cpp src/relief_hub.cpp -o erl_hub.exe
./erl_hub.exe
```

### Linux / macOS

```bash
g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude src/main.cpp src/relief_hub.cpp -o erl_hub
./erl_hub
```

The program creates `incident_history.bin` and `manifest_audit.bin` in its current working directory when records are saved.

## Sample first run
1. Select `1` to view the seeded depot inventory.
2. Select `5` to view the pre-registered fleet.
3. Select `3` to allocate supplies.
4. Select `6` multiple times to enqueue missions with different priorities.
5. Select `10` to dispatch the highest-priority pending mission.
6. Select `7` to view persisted incident history.

## Notes
- This is an educational simulation, not a production emergency dispatch system. Route speeds, fuel consumption and the volume-to-unit conversion are simplified assumptions for demonstration.
- Binary records are intended for this compiled program/platform and are not a cross-platform interchange format.
- The source is split into a header, implementation file and application entry point for modularity.

## Submission documentation
- `ERL_HUB_Project_Report.docx` — editable project report with abstract, objectives, design, class responsibilities, unit-wise OOP coverage, workflow, build instructions, test plan, limitations, and conclusion.
- `REQUIREMENT_MAPPING.md` — direct mapping from each Option 2 assignment requirement to its implementation location.
- `TEST_RESULTS.md` — preparation-time build and console smoke-test results. These do not replace testing on the student's own Windows/MinGW setup.

## Important academic note
Fill in your name, enrollment number, group/section, and instructor details on the report cover before submission. Review the code and report so you can explain the design during evaluation. This is an educational simulation, not a real emergency dispatch platform.
