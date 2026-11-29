// FacilityDatabase.cpp loads and checks Facilities.txt, displaying facilities, and searching by ID

#include "FacilityDatabase.h"
#include "Utils.h"
#include <fstream>
#include <iostream>
#include <iomanip>
using namespace std;

// Facility ID validation function
static bool isValidFacilityId(string id) {
    if (id.size() != 4 || id[0] != 'F') {
        return false;
    }
    for (int i = 1; i < 4; i++) {
        if (id[i] < '0' || id[i] > '9') {
            return false;
        }
    }
    return true;
}

// This prints a warning with the file name, line number and reason
static void printWarning(string file, int lineNumber, string reason) {
    cout << "Warning: " << file << " line " << lineNumber
         << ": rejected - " << reason << endl;
}

// this looks for the name in the building list without capitalization and returns the spelling from the list
static string findBuilding(const vector<string>& buildingNames, string name) {
    for (int i = 0; i < (int)buildingNames.size(); i++) {
        if (Utils::equalsIgnoreCase(buildingNames[i], name)) {
            return buildingNames[i];
        }
    }
    return "";
}

FacilityDatabase::FacilityDatabase() {
    accepted = 0;
    rejected = 0;
}

// this reads faciliteis.txt one line at a time. Field count, empty fields, ID format, unknown building and duplicate ID is the order they are checked in
void FacilityDatabase::loadFromFile(string path, string fileLabel, const vector<string>& buildingNames) {
    ifstream file(path.c_str());
    if (!file) {
        cout << "Error: can not open file " << fileLabel << " (" << path << "). Treating it as empty." << endl;
    }
    else {
        string rawLine;
        int lineNumber = 0;
        while (getline(file, rawLine)) {
            lineNumber++;
            string line = Utils::trim(rawLine);   // also removes a Windows \r
            if (Utils::isBlankOrComment(line)) {
                continue;
            }

            vector<string> fields = Utils::splitFields(line);
            if (fields.size() != 4) {
                printWarning(fileLabel, lineNumber,
                    "wrong number of fields (need FacilityID|FacilityName|BuildingName|Category)");
                rejected++;
                continue;
            }
            if (fields[0] == "" || fields[1] == "" || fields[2] == "" || fields[3] == "") {
                printWarning(fileLabel, lineNumber, "a required field is empty");
                rejected++;
                continue;
            }

            string id = Utils::toUpper(fields[0]);   // uppercase BEFORE checking or hashing
            if (!isValidFacilityId(id)) {
                printWarning(fileLabel, lineNumber, "invalid ID '" + id +
                    "' (must be F followed by exactly three digits)");
                rejected++;
                continue;
            }

            string building = findBuilding(buildingNames, fields[2]);
            if (building == "") {
                printWarning(fileLabel, lineNumber, "unknown building '" + fields[2] + "'");
                rejected++;
                continue;
            }

            Facility f;
            f.id = id;
            f.name = fields[1];
            f.building = building;
            f.category = fields[3];

            if (!table.insert(f)) {
                printWarning(fileLabel, lineNumber,
                    "duplicate ID '" + id + "' (first record kept)");
                rejected++;
                continue;
            }

            facilities.push_back(f);
            accepted++;
        }
    }

    cout << fileLabel << ": " << accepted << " accepted, " << rejected
        << " rejected (hash capacity " << table.getCapacity()
        << ", entries " << table.getEntries()
        << ", collisions " << table.getCollisions() << ")" << endl;
}

//This prints every facility in the order it appeared in the file
void FacilityDatabase::displayAll() const {
    if (facilities.empty()) {
        cout << "No facilities are loaded." << endl;
        return;
    }
    for (int i = 0; i < (int)facilities.size(); i++) {
        cout << facilities[i].toString() << endl;
    }
    cout << "Total facilities: " << facilities.size() << endl;
}

// There are three different possibilities: invalid format, found, or not found
void FacilityDatabase::searchById(string id) const {
    id = Utils::toUpper(Utils::trim(id));
    if (!isValidFacilityId(id)) {
        cout << "Invalid format: '" << id << "'. An ID is F followed by exactly "
             << "three digits (for example, F001)." << endl;
        return;
    }
    const Facility* result = table.find(id);   // uses the hash table, no scanning
    if (result == NULL) {
        cout << "Not found: no facility with ID " << id << "." << endl;
    } else {
        cout << "Found: " << result->toString() << endl;
    }
}

// this searches the complete name and ignores capitalization and outer spaces
void FacilityDatabase::searchByName(string name) const {
    name = Utils::trim(name);
    if (name.empty()) {
        cout << "Error: facility name cannot be blank." << endl;
        return;
    }
    int matches = 0;
    for (int i = 0; i < (int)facilities.size(); i++) {
        if (Utils::equalsIgnoreCase(facilities[i].name, name)) {
            cout << facilities[i].toString() << endl;
            matches++;
        }
    }
    if (matches == 0) {
        cout << "No facilities found with the name '" << name << "'." << endl;
    }
    cout << "Matches: " << matches << endl;
}

// this searches by complete category and ingores capitalization and outer spaces
void FacilityDatabase::searchByCategory(string category) const {
    category = Utils::trim(category);
    if (category.empty()) {
        cout << "Error: category cannot be blank." << endl;
        return;
    }
    int matches = 0;
    for (int i = 0; i < (int)facilities.size(); i++) {
        if (Utils::equalsIgnoreCase(facilities[i].category, category)) {
            cout << facilities[i].toString() << endl;
            matches++;
        }
    }
    if (matches == 0) {
        cout << "No facilities found in the category '" << category << "'." << endl;
    }
    cout << "Matches: " << matches << endl;
}
// counts facilities per category
void FacilityDatabase::categoryReport() const {
    if (facilities.empty()) {
        cout << "No facilities are available for the category report." << endl;
        cout << "Total facilities: 0" << endl;
        return;
    }
    
    vector<string> categoryNames;   // first known spelling of each category
    vector<int> categoryCounts;     // how many facilities are in each category
    for (int i = 0; i < (int)facilities.size(); i++) {
        int found = -1;
        for (int j = 0; j < (int)categoryNames.size(); j++) {
            if (Utils::equalsIgnoreCase(categoryNames[j], facilities[i].category)) {
                found = j;
            }
        }
        if (found == -1) {
            categoryNames.push_back(facilities[i].category);
            categoryCounts.push_back(1);
        } else {
            categoryCounts[found]++;
        }
    }

    int total = (int)facilities.size();   // its never 0 here so there is no divide by 0
    cout << "Category | Count | Percentage" << endl;
    cout << fixed << setprecision(1);
    for (int i = 0; i < (int)categoryNames.size(); i++) {
        double percent = 100.0 * categoryCounts[i] / total;
        cout << categoryNames[i] << " | " << categoryCounts[i] << " | " << percent << "%" << endl;
    }
    cout << "Total | " << total << " | 100.0%" << endl;
    cout.unsetf(ios::floatfield);
    cout.precision(6);
}
