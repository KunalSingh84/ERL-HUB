#include "relief_hub.hpp"
#include <cmath>
#include <cstdio>
#include <functional>
#include <iterator>
#ifdef _WIN32
#include <windows.h>
#endif

namespace ReliefOps {
namespace Logistics {

void ReliefCargo::copyName(const char* name) {
    const char* safeName = name ? name : "Unknown";
    itemName_ = new char[std::strlen(safeName) + 1];
    std::strcpy(itemName_, safeName);
}
ReliefCargo::ReliefCargo() : cargoId_(0), itemName_(nullptr), quantity_(0), unitWeightKg_(0.0), priority_(1) { copyName("Unspecified"); }
ReliefCargo::ReliefCargo(int id, const std::string& name, int quantity, double unitWeightKg, int priority)
    : cargoId_(id), itemName_(nullptr), quantity_(quantity), unitWeightKg_(unitWeightKg), priority_(priority) {
    if (quantity < 0 || unitWeightKg < 0.0 || priority < 1 || priority > 10) throw std::invalid_argument("Invalid cargo quantity, weight, or priority.");
    copyName(name.c_str());
}
ReliefCargo::ReliefCargo(const ReliefCargo& other)
    : cargoId_(other.cargoId_), itemName_(nullptr), quantity_(other.quantity_),
      unitWeightKg_(other.unitWeightKg_), priority_(other.priority_) { copyName(other.itemName_); }
ReliefCargo& ReliefCargo::operator=(const ReliefCargo& other) {
    if (this != &other) {
        char* newName = new char[std::strlen(other.itemName_) + 1];
        std::strcpy(newName, other.itemName_);
        delete[] itemName_; itemName_ = newName;
        cargoId_ = other.cargoId_; quantity_ = other.quantity_;
        unitWeightKg_ = other.unitWeightKg_; priority_ = other.priority_;
    }
    return *this;
}
ReliefCargo::~ReliefCargo() { delete[] itemName_; }
void ReliefCargo::setQuantity(int quantity) { if (quantity < 0) throw std::invalid_argument("Quantity cannot be negative."); quantity_ = quantity; }
ReliefCargo& ReliefCargo::operator+=(int amount) { if (amount < 0) throw std::invalid_argument("Cannot add a negative quantity."); quantity_ += amount; return *this; }
ReliefCargo& ReliefCargo::operator-=(int amount) { if (amount < 0 || amount > quantity_) throw std::invalid_argument("Invalid cargo deduction."); quantity_ -= amount; return *this; }
bool ReliefCargo::operator==(const ReliefCargo& other) const { return cargoId_ == other.cargoId_ && std::strcmp(itemName_, other.itemName_) == 0; }
std::ostream& operator<<(std::ostream& out, const ReliefCargo& c) {
    return out << c.cargoId_ << ' ' << std::quoted(c.getName()) << ' ' << c.quantity_ << ' ' << c.unitWeightKg_ << ' ' << c.priority_;
}
std::istream& operator>>(std::istream& in, ReliefCargo& c) {
    int id, quantity, priority; double weight; std::string name;
    if (in >> id >> std::quoted(name) >> quantity >> weight >> priority) {
        ReliefCargo temp(id, name, quantity, weight, priority); c = temp;
    }
    return in;
}

int DistributionDepot::getStock(const std::string& item) const {
    auto it = stock_.find(item); return it == stock_.end() ? 0 : it->second;
}
void DistributionDepot::restock(const std::string& item, int quantity) {
    if (quantity < 0) throw std::invalid_argument("Restock quantity cannot be negative.");
    stock_[item] += quantity;
}
void DistributionDepot::deduct(const std::string& item, int quantity) {
    if (quantity < 0 || getStock(item) < quantity) throw InventoryShortageException();
    stock_[item] -= quantity;
}
DistributionDepot& DistributionDepot::operator+=(const ReliefCargo& cargo) { restock(cargo.getName(), cargo.getQuantity()); return *this; }
DistributionDepot& DistributionDepot::operator-=(const ReliefCargo& cargo) { deduct(cargo.getName(), cargo.getQuantity()); return *this; }
void DistributionDepot::displayStock() const {
    std::cout << "\nInventory at " << depotName_ << "\n";
    std::cout << std::left << std::setw(24) << "SUPPLY ITEM" << "QUANTITY\n" << std::string(36, '-') << '\n';
    for (const auto& entry : stock_) std::cout << std::left << std::setw(24) << entry.first << entry.second << '\n';
}

int TransportVehicle::totalOperationalVehicles_ = 0;
double TransportVehicle::totalDispatchedMetricTonnes_ = 0.0;

TransportVehicle::TransportVehicle(int id, const std::string& callSign, double capacityKg, double fuelLitres)
    : vehicleId_(id), callSign_(callSign), maxPayloadKg_(capacityKg), fuelLitres_(fuelLitres),
      manifest_(nullptr), manifestSize_(0), manifestCapacity_(2) {

    if (capacityKg <= 0.0 || fuelLitres < 0.0)
        throw std::invalid_argument("Invalid vehicle capacity or fuel.");
    manifest_ = new ReliefCargo[manifestCapacity_];
    ++totalOperationalVehicles_;
}
TransportVehicle::TransportVehicle(const TransportVehicle& other)
    : vehicleId_(other.vehicleId_), callSign_(other.callSign_), maxPayloadKg_(other.maxPayloadKg_),
      fuelLitres_(other.fuelLitres_), manifest_(new ReliefCargo[other.manifestCapacity_]),
      manifestSize_(other.manifestSize_), manifestCapacity_(other.manifestCapacity_) {
    ++totalOperationalVehicles_;
    for (std::size_t i = 0; i < manifestSize_; ++i) manifest_[i] = other.manifest_[i];
}
TransportVehicle& TransportVehicle::operator=(const TransportVehicle& other) {
    if (this != &other) {
        ReliefCargo* fresh = new ReliefCargo[other.manifestCapacity_];
        for (std::size_t i = 0; i < other.manifestSize_; ++i) fresh[i] = other.manifest_[i];
        delete[] manifest_; manifest_ = fresh;
        vehicleId_ = other.vehicleId_; callSign_ = other.callSign_; maxPayloadKg_ = other.maxPayloadKg_;
        fuelLitres_ = other.fuelLitres_; manifestSize_ = other.manifestSize_; manifestCapacity_ = other.manifestCapacity_;
    }
    return *this;
}
TransportVehicle::~TransportVehicle() { delete[] manifest_; --totalOperationalVehicles_; }
void TransportVehicle::recordDispatchedTonnage(double kilograms) { if (kilograms > 0.0) totalDispatchedMetricTonnes_ += kilograms / 1000.0; }
void TransportVehicle::growManifest() {
    const std::size_t newCapacity = manifestCapacity_ * 2;
    ReliefCargo* fresh = new ReliefCargo[newCapacity];
    for (std::size_t i = 0; i < manifestSize_; ++i) fresh[i] = manifest_[i];
    delete[] manifest_; manifest_ = fresh; manifestCapacity_ = newCapacity;
}
void TransportVehicle::addToManifest(const ReliefCargo& cargo) {
    for (std::size_t i = 0; i < manifestSize_; ++i) {
        if (manifest_[i] == cargo)
            throw std::invalid_argument("Duplicate cargo manifest entry: this cargo ID and item are already loaded.");
    }
    if (getManifestWeight() + cargo.totalWeight() > maxPayloadKg_) throw CargoOverweightException();
    if (manifestSize_ == manifestCapacity_) growManifest();
    manifest_[manifestSize_++] = cargo;
}
TransportVehicle& TransportVehicle::operator-=(const ReliefCargo& cargo) {
    for (std::size_t i = 0; i < manifestSize_; ++i) {
        if (manifest_[i] == cargo) {
            for (std::size_t j = i + 1; j < manifestSize_; ++j) manifest_[j - 1] = manifest_[j];
            --manifestSize_;
            return *this;
        }
    }
    throw std::invalid_argument("Cargo identity not found in this vehicle manifest.");
}
double TransportVehicle::getManifestWeight() const {
    double total = 0.0; for (std::size_t i = 0; i < manifestSize_; ++i) total += manifest_[i].totalWeight(); return total;
}
void TransportVehicle::consumeFuel(double litres) { if (litres < 0.0 || litres > fuelLitres_) throw FuelDepletionException(); fuelLitres_ -= litres; }
const ReliefCargo& TransportVehicle::manifestAt(std::size_t index) const { if (index >= manifestSize_) throw std::out_of_range("Manifest index out of range."); return manifest_[index]; }
std::ostream& operator<<(std::ostream& out, const TransportVehicle& v) {
    out << v.vehicleId_ << ' ' << std::quoted(v.callSign_) << ' ' << v.maxPayloadKg_ << ' ' << v.fuelLitres_ << ' ' << v.manifestSize_ << '\n';
    for (std::size_t i = 0; i < v.manifestSize_; ++i) out << v.manifest_[i] << '\n';
    return out;
}
std::istream& operator>>(std::istream& in, TransportVehicle& v) {
    int id; std::string callSign; double capacity, fuel; std::size_t count = 0;
    if (!(in >> id >> std::quoted(callSign) >> capacity >> fuel >> count)) return in;
    if (capacity <= 0.0 || fuel < 0.0) { in.setstate(std::ios::failbit); return in; }
    v.vehicleId_ = id; v.callSign_ = callSign; v.maxPayloadKg_ = capacity; v.fuelLitres_ = fuel;
    v.manifestSize_ = 0;
    for (std::size_t i = 0; i < count; ++i) { ReliefCargo cargo; if (!(in >> cargo)) return in; v.addToManifest(cargo); }
    return in;
}

ReliefVehicle::ReliefVehicle(int id, const std::string& callSign, double capacityKg, double fuelLitres, double lat, double lon)
    : TransportVehicle(id, callSign, capacityKg, fuelLitres), gps_(lat, lon), lifeSupport_(true, 120), corridorDamaged_(false) {}
AerialTransport::AerialTransport(int id, const std::string& callSign, double cap, double fuel)
    : ReliefVehicle(id, callSign, cap, fuel) {}
GroundConvoy::GroundConvoy(int id, const std::string& callSign, double cap, double fuel)
    : ReliefVehicle(id, callSign, cap, fuel) {}
AmphibiousCraft::AmphibiousCraft(int id, const std::string& callSign, double cap, double fuel)
    : ReliefVehicle(id, callSign, cap, fuel) {}
AmphibiousMedicalUnit::AmphibiousMedicalUnit(int id, const std::string& callSign, double cap, double fuel)
    : ReliefVehicle(id, callSign, cap, fuel), GroundConvoy(id, callSign, cap, fuel), AmphibiousCraft(id, callSign, cap, fuel) {}
double AerialTransport::evaluateRoute(double distanceKm, bool damaged) const { if (damaged) throw DamagedCorridorException(); return distanceKm / 180.0; }
double GroundConvoy::evaluateRoute(double distanceKm, bool damaged) const { if (damaged) throw DamagedCorridorException(); return distanceKm / 55.0; }
double AmphibiousCraft::evaluateRoute(double distanceKm, bool damaged) const { if (damaged) throw DamagedCorridorException(); return distanceKm / 35.0; }
double AmphibiousMedicalUnit::evaluateRoute(double distanceKm, bool damaged) const { if (damaged) throw DamagedCorridorException(); return distanceKm / 30.0; }

void IncidentCommander::emergencyTriageOverride(ReliefCargo& cargo, int quantity, int priority) const {
    if (quantity < 0 || priority < 1 || priority > 10) throw std::invalid_argument("Invalid emergency override.");
    cargo.quantity_ = quantity; cargo.priority_ = priority;
}
ReliefCargo& IncidentCommander::prioritize(ReliefCargo& cargo, int priority) const {
    if (priority < 1 || priority > 10) throw std::invalid_argument("Priority must be between 1 and 10.");
    cargo.priority_ = priority; return cargo;
}
void allocateSupply(DistributionDepot& depot, ReliefCargo& cargo, double requestedVolumeLitres) {
    if (requestedVolumeLitres <= 0.0) throw std::invalid_argument("Requested volume must be positive.");

    const int units = static_cast<int>(std::ceil(requestedVolumeLitres));
    if (depot.getStock(cargo.getName()) < units) throw InventoryShortageException();
    depot.deduct(cargo.getName(), units); cargo.setQuantity(units);
}
void allocateSupply(DistributionDepot& depot, ReliefCargo& cargo, int urgentPatientCount, IncidentCommander& commander) {
    if (urgentPatientCount <= 0) throw std::invalid_argument("Patient count must be positive.");
    const int available = depot.getStock(cargo.getName());
    const int allocation = std::min(available, urgentPatientCount);
    if (allocation == 0) throw InventoryShortageException();
    depot.deduct(cargo.getName(), allocation);
    commander.emergencyTriageOverride(cargo, allocation, 10);
}

ReliefFleet::~ReliefFleet() { for (ReliefVehicle* vehicle : vehicles_) delete vehicle; }
void ReliefFleet::add(ReliefVehicle* vehicle) { if (!vehicle) throw std::invalid_argument("Cannot register a null vehicle."); vehicles_.push_back(vehicle); }
void ReliefFleet::dispatchAll(const Mission& mission) {
    std::cout << "\nDispatch evaluation for mission #" << mission.missionId << " - " << mission.destination << '\n';
    for (ReliefVehicle* vehicle : vehicles_) {
        try {
            const double hours = vehicle->evaluateRoute(mission.distanceKm, mission.corridorDamaged);
            const double fuelNeeded = mission.distanceKm * 0.35;
            if (vehicle->getFuel() < fuelNeeded) throw FuelDepletionException();
            vehicle->consumeFuel(fuelNeeded);
            TransportVehicle::recordDispatchedTonnage(vehicle->getManifestWeight());
            const std::size_t loadedCount = vehicle->getManifestSize();
            std::vector<ReliefCargo> delivered;
            for (std::size_t i = 0; i < loadedCount; ++i) delivered.push_back(vehicle->manifestAt(i));
            for (const ReliefCargo& cargo : delivered) (*vehicle) -= cargo;
            std::cout << "[DISPATCHED] " << vehicle->vehicleType() << " " << vehicle->getCallSign()
                      << " | ETA: " << std::fixed << std::setprecision(2) << hours << " hours\n";
        } catch (const std::exception& ex) {
            std::cout << "[NOT DISPATCHED] " << vehicle->getCallSign() << " : " << ex.what() << '\n';
        }
    }
}
void ReliefFleet::loadCargo(int vehicleId, const ReliefCargo& cargo) {
    for (ReliefVehicle* vehicle : vehicles_) {
        if (vehicle->getId() == vehicleId) { vehicle->addToManifest(cargo); return; }
    }
    throw std::invalid_argument("Vehicle ID not found in fleet.");
}
void ReliefFleet::display() const {
    std::cout << manifestHeader;
    std::for_each(vehicles_.begin(), vehicles_.end(), [](const ReliefVehicle* v) {
        std::cout << std::left << std::setw(8) << v->getId() << std::setw(25) << v->getCallSign()
                  << std::setw(34) << v->vehicleType() << std::setw(12) << v->getMaxPayload()
                  << std::setw(10) << v->getFuel() << '\n';
    });
}
std::ostream& manifestHeader(std::ostream& out) {
    return out << "\n" << std::left << std::setw(8) << "ID" << std::setw(25) << "CALL SIGN"
               << std::setw(34) << "VEHICLE TYPE" << std::setw(12) << "PAYLOAD KG" << std::setw(10) << "FUEL L"
               << "\n" << std::string(89, '-') << '\n';
}

}

namespace Inventory {
int& accessStock(std::map<std::string, int>& inventory, const std::string& item) { return inventory[item]; }
void printInventory(const std::map<std::string, int>& inventory) {
    std::cout << "\nCENTRAL INVENTORY\n";
    for (const auto& item : inventory) std::cout << std::left << std::setw(24) << item.first << item.second << '\n';
}
}

namespace Persistence {
void saveIncidentAtomic(const IncidentRecord& record, const std::string& fileName) {
    const std::string tempName = fileName + ".tmp";
    std::vector<IncidentRecord> existing = loadIncidents(fileName);
    std::fstream out(tempName, std::ios::out | std::ios::binary | std::ios::trunc);
    if (!out) throw std::runtime_error("Unable to open temporary incident log.");
    for (const auto& item : existing) out.write(reinterpret_cast<const char*>(&item), sizeof(item));
    out.write(reinterpret_cast<const char*>(&record), sizeof(record));
    out.flush();
    if (!out) { out.close(); std::remove(tempName.c_str()); throw std::runtime_error("Incident log write failed; original log retained."); }
    out.close();
#ifdef _WIN32
    const BOOL replaced = MoveFileExA(tempName.c_str(), fileName.c_str(),
                                      MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
    if (!replaced) {
        std::remove(tempName.c_str());
        throw std::runtime_error("Atomic log replacement failed; original log retained.");
    }
#else
    if (std::rename(tempName.c_str(), fileName.c_str()) != 0) {
        std::remove(tempName.c_str());
        throw std::runtime_error("Atomic log replacement failed; original log retained.");
    }
#endif
}
std::vector<IncidentRecord> loadIncidents(const std::string& fileName) {
    std::vector<IncidentRecord> records;
    std::fstream in(fileName, std::ios::in | std::ios::binary);
    if (!in) return records;
    IncidentRecord record{};
    while (in.read(reinterpret_cast<char*>(&record), sizeof(record))) records.push_back(record);
    return records;
}
void appendAuditRecord(const ReliefCargo& cargo, const std::string& fileName) {

    const int id = cargo.getId(), quantity = cargo.getQuantity(), priority = cargo.getPriority();
    const double weight = cargo.getUnitWeight();
    const std::string name = cargo.getName();
    std::vector<char> record;
    auto appendBytes = [&record](const void* data, std::size_t size) {
        const char* first = static_cast<const char*>(data);
        record.insert(record.end(), first, first + size);
    };
    const std::size_t length = name.size();
    appendBytes(&id, sizeof(id));
    appendBytes(&length, sizeof(length));
    appendBytes(name.data(), length);
    appendBytes(&quantity, sizeof(quantity));
    appendBytes(&weight, sizeof(weight));
    appendBytes(&priority, sizeof(priority));

    const std::string tempName = fileName + ".tmp";
    std::fstream out(tempName, std::ios::out | std::ios::binary | std::ios::trunc);
    if (!out) throw std::runtime_error("Unable to open temporary manifest audit file.");
    std::fstream in(fileName, std::ios::in | std::ios::binary);
    if (in) {
        std::vector<char> oldData((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        if (!oldData.empty()) out.write(oldData.data(), static_cast<std::streamsize>(oldData.size()));
    }
    out.write(record.data(), static_cast<std::streamsize>(record.size()));
    out.flush();
    if (!out) {
        out.close(); std::remove(tempName.c_str());
        throw std::runtime_error("Manifest audit write failed; original audit retained.");
    }
    out.close();
#ifdef _WIN32
    const BOOL replaced = MoveFileExA(tempName.c_str(), fileName.c_str(),
                                      MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
    if (!replaced) {
        std::remove(tempName.c_str());
        throw std::runtime_error("Atomic manifest audit replacement failed; original audit retained.");
    }
#else
    if (std::rename(tempName.c_str(), fileName.c_str()) != 0) {
        std::remove(tempName.c_str());
        throw std::runtime_error("Atomic manifest audit replacement failed; original audit retained.");
    }
#endif
}
std::vector<ReliefCargo> loadAuditRecords(const std::string& fileName) {
    std::vector<ReliefCargo> records;
    std::fstream in(fileName, std::ios::in | std::ios::binary);
    if (!in) return records;
    while (true) {
        int id = 0, quantity = 0, priority = 1;
        double weight = 0.0;
        std::size_t length = 0;
        if (!in.read(reinterpret_cast<char*>(&id), sizeof(id))) break;
        if (!in.read(reinterpret_cast<char*>(&length), sizeof(length)) || length > 4096) break;
        std::string name(length, '\0');
        if (length > 0 && !in.read(&name[0], static_cast<std::streamsize>(length))) break;
        if (!in.read(reinterpret_cast<char*>(&quantity), sizeof(quantity)) ||
            !in.read(reinterpret_cast<char*>(&weight), sizeof(weight)) ||
            !in.read(reinterpret_cast<char*>(&priority), sizeof(priority))) break;
        records.emplace_back(id, name, quantity, weight, priority);
    }
    return records;
}
}
}
