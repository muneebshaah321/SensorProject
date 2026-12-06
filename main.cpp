
#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <iomanip>
#include <cmath>

using namespace std;

// ================= LAYER 1: DOMAIN / MODEL =================

struct Sensor {
    int id;
    string name;
    double readingValue;
    string status;
};

// ================= LAYER 2: DATA ACCESS =================

class SensorRepository {
private:
    vector<Sensor> sensors;
    const string fileName = "sensors_data.txt";

    bool saveToFile(const vector<Sensor>& data) {
        ofstream file(fileName);

        if (!file.is_open())
            return false;

        for (const auto& s : data) {
            file << s.id << ","
                 << s.name << ","
                 << setprecision(10) << s.readingValue << ","
                 << s.status << "\n";
        }

        return file.good();
    }

public:
    SensorRepository() {
        loadFromFile();
    }

    void loadFromFile() {
        ifstream file(fileName);
        string line;

        if (!file.is_open())
            return;

        while (getline(file, line)) {
            stringstream ss(line);
            string id, name, value, status;

            if (getline(ss, id, ',') &&
                getline(ss, name, ',') &&
                getline(ss, value, ',') &&
                getline(ss, status)) {

                try {
                    Sensor s;
                    s.id = stoi(id);
                    s.name = name;
                    s.readingValue = stod(value);
                    s.status = status;

                    if (s.id > 0 &&
                        isfinite(s.readingValue) &&
                        s.readingValue >= -50 &&
                        s.readingValue <= 500) {
                        sensors.push_back(s);
                    }
                }
                catch (...) {
                    // Ignore invalid records
                }
            }
        }
    }

    const vector<Sensor>& getAll() const {
        return sensors;
    }

    const Sensor* findById(int id) const {
        for (const auto& s : sensors) {
            if (s.id == id)
                return &s;
        }
        return nullptr;
    }

    bool add(const Sensor& sensor) {
        vector<Sensor> updated = sensors;
        updated.push_back(sensor);

        if (!saveToFile(updated))
            return false;

        sensors = updated;
        return true;
    }

    bool update(int id, const Sensor& updatedSensor) {
        vector<Sensor> updated = sensors;

        for (auto& s : updated) {
            if (s.id == id) {
                s = updatedSensor;

                if (!saveToFile(updated))
                    return false;

                sensors = updated;
                return true;
            }
        }

        return false;
    }

    bool remove(int id) {
        vector<Sensor> updated = sensors;

        for (auto it = updated.begin(); it != updated.end(); ++it) {
            if (it->id == id) {
                updated.erase(it);

                if (!saveToFile(updated))
                    return false;

                sensors = updated;
                return true;
            }
        }

        return false;
    }
};

// ================= LAYER 3: BUSINESS LOGIC =================

class SensorService {
private:
    SensorRepository& repo;

    string calculateStatus(double value) {
        return (value > 40.0) ? "HIGH ALERT" : "NORMAL";
    }

    void validate(int id, const string& name, double value) {
        if (id <= 0)
            throw invalid_argument("Sensor ID must be positive!");

        if (name.empty() || name.find(',') != string::npos)
            throw invalid_argument("Invalid sensor name!");

        if (!isfinite(value) || value < -50 || value > 500)
            throw out_of_range("Reading must be between -50 and 500!");
    }

public:
    SensorService(SensorRepository& repository)
        : repo(repository) {}

    bool registerSensor(int id, string name, double value) {
        validate(id, name, value);

        if (repo.findById(id))
            throw invalid_argument("Sensor ID already exists!");

        Sensor s = {id, name, value, calculateStatus(value)};

        if (!repo.add(s))
            throw runtime_error("Could not save sensor data!");

        return true;
    }

    bool updateSensor(int id, string name, double value) {
        validate(id, name, value);

        if (!repo.findById(id))
            throw invalid_argument("Sensor not found!");

        Sensor s = {id, name, value, calculateStatus(value)};

        if (!repo.update(id, s))
            throw runtime_error("Could not update sensor data!");

        return true;
    }

    bool deleteSensor(int id) {
        if (!repo.remove(id))
            throw runtime_error("Sensor not found or file error!");

        return true;
    }

    const Sensor* searchSensor(int id) const {
        return repo.findById(id);
    }

    const vector<Sensor>& getAllSensors() const {
        return repo.getAll();
    }
};

// ================= LAYER 4: PRESENTATION / UI =================

int readInt(string message) {
    string line;
    int value;

    while (true) {
        cout << message;
        getline(cin, line);

        stringstream ss(line);

        if (ss >> value && (ss >> ws).eof())
            return value;

        cout << "Invalid input! Enter an integer.\n";
    }
}

double readDouble(string message) {
    string line;
    double value;

    while (true) {
        cout << message;
        getline(cin, line);

        stringstream ss(line);

        if ((ss >> value) && (ss >> ws).eof() &&
            isfinite(value))
            return value;

        cout << "Invalid input! Enter a valid number.\n";
    }
}

string readName() {
    string name;

    while (true) {
        cout << "Enter Sensor Name: ";
        getline(cin, name);

        if (!name.empty() && name.find(',') == string::npos)
            return name;

        cout << "Name cannot be empty or contain commas!\n";
    }
}

void displaySensor(const Sensor& s) {
    cout << "\nID: " << s.id
         << "\nName: " << s.name
         << "\nReading: " << s.readingValue
         << "\nStatus: " << s.status << "\n";
}

void displayAll(const SensorService& service) {
    const auto& list = service.getAllSensors();

    if (list.empty()) {
        cout << "\nNo sensors registered yet.\n";
        return;
    }

    cout << "\n========== SENSOR RECORDS ==========\n";

    for (const auto& s : list)
        displaySensor(s);
}

void printSensorsJson(const vector<Sensor>& sensors) {
    cout << "{\"ok\":true,\"sensors\":[";

    for (size_t i = 0; i < sensors.size(); i++) {
        const auto& s = sensors[i];

        if (i > 0) cout << ",";

        cout << "{\"id\":" << s.id
             << ",\"name\":\"" << s.name
             << "\",\"reading\":" << s.readingValue
             << ",\"status\":\"" << s.status
             << "\"}";
    }

    cout << "]}" << endl;
}
int main(int argc, char* argv[]) {
    SensorRepository repository;
    SensorService service(repository);
if (argc > 1 && string(argv[1]) == "view") {
    printSensorsJson(service.getAllSensors());
    return 0;
}

    while (true) {
        cout << "\n====================================\n";
        cout << "  SENSOR & DEVICE MANAGEMENT SYSTEM\n";
        cout << "====================================\n";
        cout << "1. Add Sensor\n";
        cout << "2. View All Sensors\n";
        cout << "3. Search Sensor\n";
        cout << "4. Update Sensor\n";
        cout << "5. Delete Sensor\n";
        cout << "6. Exit\n";

        int choice = readInt("Select option: ");

        try {
            if (choice == 1) {
                int id = readInt("Enter Sensor ID: ");
                string name = readName();
                double value = readDouble("Enter Reading: ");

                service.registerSensor(id, name, value);
                cout << "\nSensor added successfully!\n";
            }

            else if (choice == 2) {
                displayAll(service);
            }

            else if (choice == 3) {
                int id = readInt("Enter Sensor ID to search: ");
                const Sensor* s = service.searchSensor(id);

                if (s)
                    displaySensor(*s);
                else
                    cout << "Sensor not found!\n";
            }

            else if (choice == 4) {
                int id = readInt("Enter Sensor ID to update: ");

                const Sensor* existing = service.searchSensor(id);

                if (!existing) {
                    cout << "Sensor not found!\n";
                    continue;
                }

                string name = readName();
                double value = readDouble("Enter New Reading: ");

                service.updateSensor(id, name, value);
                cout << "Sensor updated successfully!\n";
            }

            else if (choice == 5) {
                int id = readInt("Enter Sensor ID to delete: ");

                service.deleteSensor(id);
                cout << "Sensor deleted successfully!\n";
            }

            else if (choice == 6) {
                cout << "\nThank you for using Sensor Management System!\n";
                break;
            }

            else {
                cout << "Invalid menu option!\n";
            }
        }
        catch (const exception& e) {
            cout << "\nERROR: " << e.what() << "\n";
        }
    }

    return 0;
}
