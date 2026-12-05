#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <stdexcept>

// ================= LAYER 1: DOMAIN / MODEL =================
struct Sensor {
    int id;
    std::string name;
    double readingValue;
    std::string status;
};

// ================= LAYER 2: DATA ACCESS (REPOSITORY) =================
class SensorRepository {
private:
    std::vector<Sensor> sensors;
    const std::string fileName = "sensors_data.txt";

public:
    void save(const Sensor& sensor) {
        sensors.push_back(sensor);
        std::ofstream file(fileName, std::ios::app);
        if (file.is_open()) {
            file << sensor.id << "," << sensor.name << "," 
                 << sensor.readingValue << "," << sensor.status << "\n";
            file.close();
        }
    }

    std::vector<Sensor> getAll() const {
        return sensors;
    }
};

// ================= LAYER 3: BUSINESS LOGIC (SERVICE) =================
class SensorService {
private:
    SensorRepository& repo;

public:
    SensorService(SensorRepository& repository) : repo(repository) {}

    void registerSensor(int id, std::string name, double value) {
        if (id <= 0) {
            throw std::invalid_argument("Error: Sensor ID 0 se badi honi chahiye!");
        }
        if (value < -50.0 || value > 500.0) {
            throw std::out_of_range("Error: Reading valid range (-50 to 500) se bahar hai!");
        }
        std::string status = (value > 40.0) ? "HIGH ALERT" : "NORMAL";
        repo.save({id, name, value, status});
    }

    std::vector<Sensor> getAllSensors() const {
        return repo.getAll();
    }
};

// ================= LAYER 4: PRESENTATION (UI) =================
int main() {
    SensorRepository repository;
    SensorService service(repository);
    int choice;

    while (true) {
        std::cout << "\n=== LAYERED SENSOR & DEVICE MANAGEMENT SYSTEM ===\n";
        std::cout << "1. Add Sensor Reading\n";
        std::cout << "2. View All Logged Sensors\n";
        std::cout << "3. Exit\n";
        std::cout << "Select option: ";
        std::cin >> choice;

        if (choice == 1) {
            int id;
            std::string name;
            double value;
            std::cout << "Enter Sensor ID: ";
            std::cin >> id;
            std::cout << "Enter Sensor Name (e.g., DHT11): ";
            std::cin >> name;
            std::cout << "Enter Reading Value: ";
            std::cin >> value;

            try {
                service.registerSensor(id, name, value);
                std::cout << ">> Success: Sensor data validated & saved!\n";
            } catch (const std::exception& e) {
                std::cout << ">> " << e.what() << "\n";
            }
        } else if (choice == 2) {
            auto list = service.getAllSensors();
            std::cout << "\n--- Saved Sensor Logs ---\n";
            for (const auto& s : list) {
                std::cout << "ID: " << s.id << " | Name: " << s.name
                          << " | Value: " << s.readingValue 
                          << " | Status: [" << s.status << "]\n";
            }
        } else if (choice == 3) {
            break;
        } else {
            std::cout << "Invalid option!\n";
        }
    }
    return 0;
}
