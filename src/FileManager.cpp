// FileManager.cpp
// Author: Satyam Tripathy

#include <fstream>
#include <sstream>
#include "FileManager.h"
#include "InputHelper.h"
#include "SafeFile.h"

using namespace std;

const string MASTER_FILE = "equipment.txt";

string getDepartmentFile(string department) {
    for (int i = 0; i < DEPARTMENT_COUNT; i++)
        if (DEPARTMENTS[i] == department)
            return DEPARTMENT_FILES[i];
    return "";
}

// One line of a data file: id|name|department|type|status
static void writeRecord(ostream& file, const Equipment* e) {
    file << e->getId() << "|"
         << e->getName() << "|"
         << e->getDepartment() << "|"
         << e->getType() << "|"
         << e->getStatus() << "\n";
}

bool saveFiles(const EquipmentList& list) {
    // Master file
    ostringstream master;
    for (Node* current = list.getHead(); current != nullptr; current = current->next)
        writeRecord(master, current->data);

    bool ok = saveTextFile(MASTER_FILE, master.str());

    // Department files are synchronized copies of the master data.
    for (int i = 0; i < DEPARTMENT_COUNT; i++) {
        ostringstream file;
        for (Node* current = list.getHead(); current != nullptr; current = current->next)
            if (current->data->getDepartment() == DEPARTMENTS[i])
                writeRecord(file, current->data);

        ok = saveTextFile(DEPARTMENT_FILES[i], file.str()) && ok;
    }

    return ok;
}

void loadEquipment(EquipmentList& list) {
    ifstream file(MASTER_FILE);

    if (!file)
        return;

    string line;
    int lineNumber = 0;

    while (getline(file, line)) {
        lineNumber++;

        if (!line.empty() && line.back() == '\r')   // file saved on Windows
            line.pop_back();

        if (line.empty())
            continue;

        stringstream ss(line);
        string idStr, name, department, type, status;

        getline(ss, idStr, '|');
        getline(ss, name, '|');
        getline(ss, department, '|');
        getline(ss, type, '|');
        getline(ss, status, '|');

        // A damaged line is skipped instead of crashing the program.
        if (!isNumber(idStr) || idStr.size() > 9) {
            cout << "Skipping line " << lineNumber << " of equipment.txt: bad ID.\n";
            continue;
        }

        int id = stoi(idStr);

        if (list.findById(id) != nullptr) {
            cout << "Skipping line " << lineNumber << " of equipment.txt: duplicate ID " << id << ".\n";
            continue;
        }

        Equipment* e = createEquipment(id, name, department, type, status);

        if (e == nullptr) {
            cout << "Skipping line " << lineNumber << " of equipment.txt: unknown type \"" << type << "\".\n";
            continue;
        }

        list.add(e);
    }

    file.close();
}
