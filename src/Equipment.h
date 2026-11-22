// Equipment.h
// The Equipment base class and its three subclasses.
// Shows inheritance (subclasses) and runtime polymorphism: getCategory() and
// getPriority() are virtual, and each subclass gives its own answer.
// Author: Bhaskar Dev

#ifndef BIOFIX_EQUIPMENT_H
#define BIOFIX_EQUIPMENT_H

#include <iomanip>
#include <iostream>
#include <string>
#include "Constants.h"

// -------------------- OOP: BASE CLASS --------------------
class Equipment {
protected:
    int id;
    std::string name;
    std::string department;
    std::string type;
    std::string status;

public:
    Equipment(int i, std::string n, std::string d, std::string t, std::string s)
        : id(i), name(n), department(d), type(t), status(s) {}

    virtual ~Equipment() {}

    int getId() const { return id; }
    std::string getName() const { return name; }
    std::string getDepartment() const { return department; }
    std::string getType() const { return type; }
    std::string getStatus() const { return status; }

    void setName(std::string n) { name = n; }
    void setDepartment(std::string d) { department = d; }
    void setType(std::string t) { type = t; }
    void setStatus(std::string s) { status = s; }

    // Runtime polymorphism: each subclass answers these differently.
    virtual std::string getCategory() const = 0;

    // Repair priority used by the maintenance queue (1 = most urgent).
    virtual int getPriority() const = 0;

    // display() calls getCategory(), so the subclass's own version runs.
    // setw(n) gives each column a fixed width, so the table lines up.
    virtual void display() const {
        std::cout << std::left << std::setw(6) << id << std::setw(32) << name
             << std::setw(15) << getCategory() << status << std::endl;
    }
};

// -------------------- INHERITANCE --------------------
class LifeSupportEquipment : public Equipment {
public:
    LifeSupportEquipment(int i, std::string n, std::string d, std::string s)
        : Equipment(i, n, d, TYPE_LIFE_SUPPORT, s) {}

    std::string getCategory() const override {
        return TYPE_LIFE_SUPPORT;
    }

    int getPriority() const override {
        return PRIORITY_URGENT;   // a patient may depend on it
    }
};

class ImagingEquipment : public Equipment {
public:
    ImagingEquipment(int i, std::string n, std::string d, std::string s)
        : Equipment(i, n, d, TYPE_IMAGING, s) {}

    std::string getCategory() const override {
        return TYPE_IMAGING;
    }

    int getPriority() const override {
        return PRIORITY_HIGH;
    }
};

class DiagnosticEquipment : public Equipment {
public:
    DiagnosticEquipment(int i, std::string n, std::string d, std::string s)
        : Equipment(i, n, d, TYPE_DIAGNOSTIC, s) {}

    std::string getCategory() const override {
        return TYPE_DIAGNOSTIC;
    }

    int getPriority() const override {
        return PRIORITY_NORMAL;
    }
};

// The header line for a table of equipment (matches display()).
inline void printEquipmentHeader() {
    std::cout << std::left << std::setw(6) << "ID" << std::setw(32) << "Name" << std::setw(15) << "Type" << "Status\n";
    std::cout << std::string(70, '-') << "\n";
}

// Picks the right subclass for a type name (defined in Equipment.cpp).
// Returns nullptr for an unknown type.
Equipment* createEquipment(int id, std::string name, std::string department,
                           std::string type, std::string status);

#endif
