# CIC-211 Option 2 — Requirement Mapping

| Assignment requirement | Implementation location |
|---|---|
| `ReliefOps::Logistics` and `ReliefOps::Inventory` namespaces | `include/relief_hub.hpp`, `src/relief_hub.cpp` |
| Overloaded supply allocation (volume and medical triage) | `allocateSupply(...)` overloads in `src/relief_hub.cpp` |
| Call-by-reference and return-by-reference | `setLocation(double&, double&)`, `Inventory::accessStock(...)`, `IncidentCommander::prioritize(...)` |
| Inline distance and payload utilities | `calculateDistance(...)`, `calculatePayloadPercentage(...)` |
| Friend class `IncidentCommander` | `ReliefCargo` declaration and commander methods |
| `ReliefCargo`, `DistributionDepot`, `TransportVehicle` abstraction | Header and implementation files |
| Static operational vehicle count and dispatched metric tonnes | `TransportVehicle` static data/functions |
| Dynamic manifest, copy constructor, assignment and destructor | `TransportVehicle` |
| Deep-copy cargo name | `ReliefCargo` copy constructor, assignment and destructor |
| `+=`, `-=`, `==`, `<<`, `>>` overloads | `ReliefCargo`, `DistributionDepot`, `TransportVehicle` |
| Duplicate manifest protection using cargo identity | `TransportVehicle::addToManifest(...)` checks `ReliefCargo::operator==` before insertion |
| `ReliefVehicle` hierarchy | `AerialTransport`, `GroundConvoy`, `AmphibiousCraft` |
| Virtual inheritance / diamond resolution | `AmphibiousMedicalUnit` |
| Composition | `GPSBeacon` and `EmergencyLifeSupportUnit` members in `ReliefVehicle` |
| Runtime polymorphism and virtual destructor | `ReliefFleet` stores `ReliefVehicle*` and deletes through base pointers |
| Custom exceptions | Cargo, fuel, corridor and inventory exception classes |
| Binary persistence and atomic replacement | `Persistence::saveIncidentAtomic`, `loadIncidents`, `appendAuditRecord`, `loadAuditRecords`; temporary-file write and replacement |
| Generic template priority queue | `PriorityDispatchQueue<T, Compare>` |
| STL vector, map, unordered_map, sort, for_each | Fleet, queue, inventory, analytics and fleet display |
| Custom functor | `UrgencyFunctor` sorts by descending medical priority, then ascending distance |
| Custom stream manipulator | `manifestHeader` |

## Priority queue demonstration

1. Select menu option `6` and enter a mission with a lower priority (for example, priority `2`).
2. Select option `6` again and enter another mission with a higher priority (for example, priority `9`).
3. Select option `10`. The priority-9 mission is dispatched first, even though it was entered second.
4. Select option `10` again to dispatch the remaining queued mission.

## End-to-end relief operation

Allocate supplies with menu option `3`, load the allocated cargo using option `9` (vehicle ID `101` is the preloaded ground truck), enqueue one or more missions using option `6`, dispatch the next highest-priority mission using option `10`, then inspect the incident log using option `7`. Option `5` displays static fleet and dispatched-tonnage analytics.
