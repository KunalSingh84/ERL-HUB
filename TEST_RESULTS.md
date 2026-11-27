# ERL-HUB — Build and Test Results

## Build check

Command:

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude src/main.cpp src/relief_hub.cpp -o erl_hub
```

Result: **Passed** in the preparation environment with no compiler diagnostics.

## Automated console smoke tests

| Test | Scenario | Result |
|---|---|---|
| ST-01 | Launch application and display menu | Passed |
| ST-02 | Enqueue two missions with priorities 2 and 9 | Passed — both remained pending |
| ST-03 | Dispatch next mission | Passed — priority-9 mission was selected first |
| ST-04 | Save incident record after dispatch | Passed — incident record written |
| ST-05 | Exit with another mission pending | Passed — pending queue count displayed |

## Source-level safeguards reviewed

- `TransportVehicle::addToManifest` now checks existing entries using `ReliefCargo::operator==` and rejects duplicate cargo identities.
- The queue uses `UrgencyFunctor`, ordering higher medical priority first and shorter distance first when priorities are equal.
- Incident and manifest audit updates use temporary files followed by replacement of the original file.

## Manual checks recommended on the submission computer

Run the build command in the README and exercise the menu using the demonstration steps in `REQUIREMENT_MAPPING.md`. Also verify the expected student details on the report cover. The application is an educational simulation, not a production emergency dispatch platform.
