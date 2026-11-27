#include "relief_hub.hpp"
#include <limits>

using namespace ReliefOps::Logistics;

void showMenu() {
    std::cout << "\n========== ERL-HUB: EMERGENCY RELIEF LOGISTICS HUB =========="
              << "\n1. View depot inventory"
              << "\n2. Restock supplies"
              << "\n3. Allocate supplies to a mission"
              << "\n4. Register a relief vehicle"
              << "\n5. View registered fleet"
              << "\n6. Create and dispatch a mission"
              << "\n7. View saved incident history"
              << "\n8. Demonstrate cargo manifest operators"
              << "\n9. Load last allocated cargo onto a vehicle"
              << "\n10. Dispatch highest-priority queued mission"
              << "\n0. Exit"
              << "\nChoose an option: ";
}

int main() {
    try {
        DistributionDepot depot("MAIT Regional Relief Depot");
        depot.restock("Ration Kits", 500);
        depot.restock("Trauma Medicine", 250);
        depot.restock("Clean Water", 800);
        depot.restock("Thermal Blankets", 400);

        ReliefFleet fleet;
        fleet.add(new GroundConvoy(101, "NDRF-TRUCK-01", 8000, 500));
        fleet.add(new AerialTransport(202, "MED-HELI-02", 1200, 300));
        fleet.add(new AmphibiousCraft(303, "RESCUE-BOAT-03", 2500, 220));
        fleet.add(new AmphibiousMedicalUnit(404, "HYBRID-MED-04", 1800, 260));

        PriorityDispatchQueue<Mission, UrgencyFunctor> dispatchQueue;
        IncidentCommander commander;
        std::map<std::string, int> analytics;
        ReliefCargo lastCargo;
        bool hasLastCargo = false;
        int nextMissionId = 1001;
        int choice = -1;

        do {
            showMenu();
            if (!(std::cin >> choice)) { std::cin.clear(); std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); choice = -1; }
            try {
                if (choice == 1) {
                    depot.displayStock();
                } else if (choice == 2) {
                    std::string item; int quantity;
                    std::cout << "Supply name (use underscores for spaces): "; std::cin >> item;
                    std::replace(item.begin(), item.end(), '_', ' ');
                    std::cout << "Quantity to add: "; std::cin >> quantity;
                    depot.restock(item, quantity);
                    std::cout << "Restock completed.\n";
                } else if (choice == 3) {
                    int type; std::cout << "Allocation type (1=volume-based, 2=urgent medical triage): "; std::cin >> type;
                    int id, quantity, priority; double unitWeight; std::string item;
                    std::cout << "Cargo ID, item name (underscores instead of spaces), units, unit weight (kg), priority (1-10): ";
                    std::cin >> id >> item >> quantity >> unitWeight >> priority;
                    std::replace(item.begin(), item.end(), '_', ' ');
                    ReliefCargo cargo(id, item, 0, unitWeight, priority);
                    if (type == 1) {
                        double litres; std::cout << "Requested volume/units (1 unit = 1 litre in this simulation): "; std::cin >> litres;
                        allocateSupply(depot, cargo, litres);
                    } else {
                        int patients; std::cout << "Urgent patient count: "; std::cin >> patients;
                        allocateSupply(depot, cargo, patients, commander);
                    }
                    lastCargo = cargo; hasLastCargo = true;
                    depot.displayStock();
                    std::cout << "Allocated cargo: " << cargo.getName() << " x " << cargo.getQuantity() << '\n';
                    ReliefOps::Persistence::appendAuditRecord(cargo, "manifest_audit.bin");
                } else if (choice == 4) {
                    int type, id; std::string callSign; double capacity, fuel;
                    std::cout << "Vehicle type (1=Ground truck, 2=Helicopter, 3=Amphibious boat, 4=Hybrid medical unit): "; std::cin >> type;
                    std::cout << "Vehicle ID, call sign (no spaces), payload capacity kg, fuel litres: ";
                    std::cin >> id >> callSign >> capacity >> fuel;
                    if (type == 1) fleet.add(new GroundConvoy(id, callSign, capacity, fuel));
                    else if (type == 2) fleet.add(new AerialTransport(id, callSign, capacity, fuel));
                    else if (type == 3) fleet.add(new AmphibiousCraft(id, callSign, capacity, fuel));
                    else if (type == 4) fleet.add(new AmphibiousMedicalUnit(id, callSign, capacity, fuel));
                    else throw std::invalid_argument("Unknown vehicle type.");
                    std::cout << "Vehicle registered.\n";
                } else if (choice == 5) {
                    fleet.display();
                    std::cout << "Operational vehicle count (static analytics): " << TransportVehicle::getTotalOperationalVehicles() << '\n';
                    std::cout << "Total dispatched cargo (metric tonnes): " << TransportVehicle::getTotalDispatchedMetricTonnes() << '\n';
                } else if (choice == 6) {
                    std::string destination; int priority, damaged; double distance;
                    std::cout << "Destination (use_underscores): "; std::cin >> destination;
                    std::replace(destination.begin(), destination.end(), '_', ' ');
                    std::cout << "Medical priority (1-10), distance km, damaged corridor? (1=yes, 0=no): ";
                    std::cin >> priority >> distance >> damaged;
                    if (priority < 1 || priority > 10 || distance <= 0) throw std::invalid_argument("Invalid mission parameters.");
                    Mission mission(nextMissionId++, destination, priority, distance, damaged != 0);
                    dispatchQueue.push(mission);
                    std::cout << "Mission queued successfully. Pending missions: " << dispatchQueue.size()
                              << ". Highest medical priority (then shortest distance) is selected first.\n";
                } else if (choice == 7) {
                    const auto records = ReliefOps::Persistence::loadIncidents("incident_history.bin");
                    std::cout << "\nSAVED INCIDENT HISTORY (" << records.size() << " records)\n";
                    for (const auto& r : records)
                        std::cout << "Mission #" << r.missionId << " | " << r.destination << " | Priority " << r.priority
                                  << " | " << r.distanceKm << " km | " << r.vehicleType << '\n';
                    if (records.empty()) std::cout << "No incident records found yet.\n";
                    const auto audits = ReliefOps::Persistence::loadAuditRecords("manifest_audit.bin");
                    std::cout << "\nMANIFEST AUDIT RECORDS (" << audits.size() << " records)\n";
                    for (const auto& cargo : audits)
                        std::cout << "Cargo #" << cargo.getId() << " | " << cargo.getName() << " | Quantity "
                                  << cargo.getQuantity() << " | Priority " << cargo.getPriority() << '\n';
                } else if (choice == 9) {
                    if (!hasLastCargo) throw std::invalid_argument("Allocate supplies first using option 3.");
                    int vehicleId; std::cout << "Enter vehicle ID: "; std::cin >> vehicleId;
                    fleet.loadCargo(vehicleId, lastCargo);
                    std::cout << "Cargo loaded onto vehicle manifest.\n";
                } else if (choice == 8) {
                    ReliefCargo cargoA(501, "Thermal Blankets", 20, 1.2, 6);
                    ReliefCargo cargoB(cargoA);
                    cargoB += 5;
                    std::cout << "Original cargo: " << cargoA << "\nCopied and updated cargo: " << cargoB << '\n';
                    std::cout << "Manifest identity equal? " << (cargoA == cargoB ? "Yes" : "No") << '\n';
                    depot += cargoB;
                    std::cout << "Depot restocked using overloaded += operator.\n";
                    if (hasLastCargo) std::cout << "Last allocated cargo: " << lastCargo.getName() << '\n';
                } else if (choice == 10) {
                    if (dispatchQueue.empty()) {
                        std::cout << "No pending missions in the dispatch queue.\n";
                    } else {
                        Mission selected = dispatchQueue.pop();
                        std::cout << "Selected mission #" << selected.missionId << " from priority queue.\n";
                        fleet.dispatchAll(selected);
                        ReliefOps::Persistence::IncidentRecord record{};
                        record.missionId = selected.missionId;
                        record.priority = selected.medicalPriority;
                        record.distanceKm = selected.distanceKm;
                        std::strncpy(record.destination, selected.destination.c_str(), sizeof(record.destination) - 1);
                        std::strncpy(record.vehicleType, "Multi-agency fleet", sizeof(record.vehicleType) - 1);
                        record.vehicleId = 0;
                        ReliefOps::Persistence::saveIncidentAtomic(record, "incident_history.bin");
                        ReliefOps::Inventory::accessStock(analytics, "missions_dispatched")++;
                        std::cout << "Incident saved. Missions dispatched: " << analytics["missions_dispatched"]
                                  << ". Pending missions: " << dispatchQueue.size() << '\n';
                    }
                } else if (choice == 0) {
                    std::cout << "Closing ERL-HUB. Pending missions: " << dispatchQueue.size()
                              << ". Incident and audit files are preserved.\n";
                } else {
                    std::cout << "Invalid option. Please choose again.\n";
                }
            } catch (const std::exception& ex) {
                std::cout << "\n[OPERATION ERROR] " << ex.what() << '\n';
            }
        } while (choice != 0);
    } catch (const std::exception& ex) {
        std::cerr << "Fatal application error: " << ex.what() << '\n';
        return 1;
    }
    return 0;
}
