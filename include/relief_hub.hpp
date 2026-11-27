#ifndef RELIEF_HUB_HPP
#define RELIEF_HUB_HPP

#include <algorithm>
#include <cstring>
#include <cmath>
#include <exception>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

namespace ReliefOps {

namespace Logistics {

inline double calculateDistance(double x1, double y1, double x2, double y2) {
    const double dx = x2 - x1, dy = y2 - y1;
    return std::sqrt(dx * dx + dy * dy);
}
inline double calculatePayloadPercentage(double loadKg, double capacityKg) {
    return capacityKg <= 0.0 ? 0.0 : (loadKg / capacityKg) * 100.0;
}

class CargoOverweightException : public std::exception {
public:
    const char* what() const noexcept override { return "Cargo exceeds the vehicle's maximum payload capacity."; }
};
class FuelDepletionException : public std::exception {
public:
    const char* what() const noexcept override { return "Vehicle does not have sufficient fuel for this mission."; }
};
class DamagedCorridorException : public std::exception {
public:
    const char* what() const noexcept override { return "The selected route passes through a damaged or blocked corridor."; }
};
class InventoryShortageException : public std::exception {
public:
    const char* what() const noexcept override { return "Insufficient stock available at the distribution depot."; }
};

struct GPSBeacon {
    double latitude;
    double longitude;
    GPSBeacon(double lat = 0.0, double lon = 0.0) : latitude(lat), longitude(lon) {}
    void update(double& lat, double& lon) { latitude = lat; longitude = lon; }
};

struct EmergencyLifeSupportUnit {
    bool medicalKitReady;
    int oxygenMinutes;
    EmergencyLifeSupportUnit(bool ready = true, int oxygen = 120)
        : medicalKitReady(ready), oxygenMinutes(oxygen) {}
    bool isOperational() const { return medicalKitReady && oxygenMinutes > 0; }
};

class IncidentCommander;

class ReliefCargo {
    friend class IncidentCommander;
private:
    int cargoId_;
    char* itemName_;
    int quantity_;
    double unitWeightKg_;
    int priority_;
    void copyName(const char* name);
public:
    ReliefCargo();
    ReliefCargo(int id, const std::string& name, int quantity, double unitWeightKg, int priority = 1);
    ReliefCargo(const ReliefCargo& other);
    ReliefCargo& operator=(const ReliefCargo& other);
    ~ReliefCargo();

    int getId() const { return cargoId_; }
    std::string getName() const { return itemName_ ? itemName_ : "Unknown"; }
    int getQuantity() const { return quantity_; }
    double getUnitWeight() const { return unitWeightKg_; }
    int getPriority() const { return priority_; }
    double totalWeight() const { return quantity_ * unitWeightKg_; }
    void setQuantity(int quantity);

    ReliefCargo& operator+=(int amount);
    ReliefCargo& operator-=(int amount);
    bool operator==(const ReliefCargo& other) const;
    friend std::ostream& operator<<(std::ostream& out, const ReliefCargo& cargo);
    friend std::istream& operator>>(std::istream& in, ReliefCargo& cargo);
};

class DistributionDepot {
private:
    std::string depotName_;
    std::unordered_map<std::string, int> stock_;
public:
    explicit DistributionDepot(const std::string& name = "Central Depot") : depotName_(name) {}
    const std::string& getName() const { return depotName_; }
    int getStock(const std::string& item) const;
    void restock(const std::string& item, int quantity);
    void deduct(const std::string& item, int quantity);
    DistributionDepot& operator+=(const ReliefCargo& cargo);
    DistributionDepot& operator-=(const ReliefCargo& cargo);
    void displayStock() const;
};

class TransportVehicle {
private:
    int vehicleId_;
    std::string callSign_;
    double maxPayloadKg_;
    double fuelLitres_;
    ReliefCargo* manifest_;
    std::size_t manifestSize_;
    std::size_t manifestCapacity_;
    static int totalOperationalVehicles_;
    static double totalDispatchedMetricTonnes_;
    void growManifest();
public:
    TransportVehicle(int id, const std::string& callSign, double capacityKg, double fuelLitres);
    TransportVehicle(const TransportVehicle& other);
    TransportVehicle& operator=(const TransportVehicle& other);
    virtual ~TransportVehicle();
    void addToManifest(const ReliefCargo& cargo);
    TransportVehicle& operator-=(const ReliefCargo& cargo);
    double getManifestWeight() const;
    double getMaxPayload() const { return maxPayloadKg_; }
    double getFuel() const { return fuelLitres_; }
    void consumeFuel(double litres);
    int getId() const { return vehicleId_; }
    const std::string& getCallSign() const { return callSign_; }
    std::size_t getManifestSize() const { return manifestSize_; }
    static int getTotalOperationalVehicles() { return totalOperationalVehicles_; }
    static double getTotalDispatchedMetricTonnes() { return totalDispatchedMetricTonnes_; }
    static void recordDispatchedTonnage(double kilograms);
    const ReliefCargo& manifestAt(std::size_t index) const;
    friend std::ostream& operator<<(std::ostream& out, const TransportVehicle& vehicle);
    friend std::istream& operator>>(std::istream& in, TransportVehicle& vehicle);
};

class ReliefVehicle : public TransportVehicle {
protected:
    GPSBeacon gps_;
    EmergencyLifeSupportUnit lifeSupport_;
    bool corridorDamaged_;
public:
    ReliefVehicle(int id, const std::string& callSign, double capacityKg, double fuelLitres,
                  double lat = 0.0, double lon = 0.0);
    virtual ~ReliefVehicle() {}
    virtual std::string vehicleType() const = 0;
    virtual double evaluateRoute(double distanceKm, bool corridorDamaged) const = 0;
    void setLocation(double& lat, double& lon) { gps_.update(lat, lon); }
    const GPSBeacon& getGPS() const { return gps_; }
    bool hasLifeSupport() const { return lifeSupport_.isOperational(); }
};

class AerialTransport : virtual public ReliefVehicle {
public:
    AerialTransport(int id, const std::string& callSign, double capacityKg, double fuelLitres);
    std::string vehicleType() const override { return "Aerial Transport"; }
    double evaluateRoute(double distanceKm, bool corridorDamaged) const override;
};
class GroundConvoy : virtual public ReliefVehicle {
public:
    GroundConvoy(int id, const std::string& callSign, double capacityKg, double fuelLitres);
    std::string vehicleType() const override { return "Ground Convoy"; }
    double evaluateRoute(double distanceKm, bool corridorDamaged) const override;
};
class AmphibiousCraft : virtual public ReliefVehicle {
public:
    AmphibiousCraft(int id, const std::string& callSign, double capacityKg, double fuelLitres);
    std::string vehicleType() const override { return "Amphibious Craft"; }
    double evaluateRoute(double distanceKm, bool corridorDamaged) const override;
};

class AmphibiousMedicalUnit : public GroundConvoy, public AmphibiousCraft {
public:
    AmphibiousMedicalUnit(int id, const std::string& callSign, double capacityKg, double fuelLitres);
    std::string vehicleType() const override { return "Amphibious Mobile Medical Unit"; }
    double evaluateRoute(double distanceKm, bool corridorDamaged) const override;
};

struct Mission {
    int missionId;
    std::string destination;
    int medicalPriority;
    double distanceKm;
    bool corridorDamaged;
    Mission(int id = 0, const std::string& place = "Unassigned", int priority = 1,
            double distance = 0.0, bool damaged = false)
        : missionId(id), destination(place), medicalPriority(priority), distanceKm(distance), corridorDamaged(damaged) {}
    bool operator<(const Mission& other) const { return medicalPriority < other.medicalPriority; }
};

struct UrgencyFunctor {
    bool operator()(const Mission& a, const Mission& b) const {
        if (a.medicalPriority != b.medicalPriority) return a.medicalPriority > b.medicalPriority;
        return a.distanceKm < b.distanceKm;
    }
};

template <typename T, typename Compare = std::less<T>>
class PriorityDispatchQueue {
private:
    std::vector<T> items_;
    Compare compare_;
public:
    void push(const T& item) { items_.push_back(item); std::sort(items_.begin(), items_.end(), compare_); }
    bool empty() const { return items_.empty(); }
    std::size_t size() const { return items_.size(); }
    const T& top() const { if (empty()) throw std::out_of_range("Dispatch queue is empty."); return items_.front(); }
    T pop() { if (empty()) throw std::out_of_range("Dispatch queue is empty."); T item = items_.front(); items_.erase(items_.begin()); return item; }
};

class IncidentCommander {
public:

    void emergencyTriageOverride(ReliefCargo& cargo, int quantity, int priority) const;
    ReliefCargo& prioritize(ReliefCargo& cargo, int priority) const;
};

void allocateSupply(DistributionDepot& depot, ReliefCargo& cargo, double requestedVolumeLitres);
void allocateSupply(DistributionDepot& depot, ReliefCargo& cargo, int urgentPatientCount,
                    IncidentCommander& commander);

class ReliefFleet {
private:
    std::vector<ReliefVehicle*> vehicles_;
public:
    ReliefFleet() = default;
    ReliefFleet(const ReliefFleet&) = delete;
    ReliefFleet& operator=(const ReliefFleet&) = delete;
    ~ReliefFleet();
    void add(ReliefVehicle* vehicle);
    void dispatchAll(const Mission& mission);
    void loadCargo(int vehicleId, const ReliefCargo& cargo);
    void display() const;
    std::size_t size() const { return vehicles_.size(); }
};

std::ostream& manifestHeader(std::ostream& out);

}

namespace Inventory {

int& accessStock(std::map<std::string, int>& inventory, const std::string& item);
void printInventory(const std::map<std::string, int>& inventory);
}

namespace Persistence {
using Logistics::ReliefCargo;
struct IncidentRecord {
    int missionId;
    int vehicleId;
    int priority;
    double distanceKm;
    char destination[64];
    char vehicleType[48];
};
void saveIncidentAtomic(const IncidentRecord& record, const std::string& fileName);
std::vector<IncidentRecord> loadIncidents(const std::string& fileName);
void appendAuditRecord(const ReliefCargo& cargo, const std::string& fileName);
std::vector<ReliefCargo> loadAuditRecords(const std::string& fileName);
}

}

#endif
