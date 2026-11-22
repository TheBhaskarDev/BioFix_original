// Constants.h
// Every fixed text and number the program relies on, written ONCE.
// If a name changes, it changes here and everywhere at the same time,
// and a typo becomes a compile error instead of a silent bug.
// Module owner: Bhaskar Dev

#ifndef BIOFIX_CONSTANTS_H
#define BIOFIX_CONSTANTS_H

#include <string>

// ---------------- equipment status ----------------
const std::string STATUS_WORKING     = "Working";
const std::string STATUS_MAINTENANCE = "Under Maintenance";
const std::string STATUS_UNAVAILABLE = "Unavailable";

// ---------------- equipment type ----------------
const std::string TYPE_LIFE_SUPPORT = "Life Support";
const std::string TYPE_IMAGING      = "Imaging";
const std::string TYPE_DIAGNOSTIC   = "Diagnostic";

// ---------------- departments and their files (same order) ----------------
const int DEPARTMENT_COUNT = 6;

const std::string DEPARTMENTS[DEPARTMENT_COUNT] = {
    "Radiology", "ICU", "Cardiology", "Operation Theatre", "Laboratory", "Emergency"
};

const std::string DEPARTMENT_FILES[DEPARTMENT_COUNT] = {
    "radiology.txt", "icu.txt", "cardiology.txt", "operation_theatre.txt", "laboratory.txt", "emergency.txt"
};

// ---------------- repair priority ----------------
// A plain enum, so the values are still the numbers 1, 2 and 3 in the data files.
enum Priority {
    PRIORITY_URGENT = 1,
    PRIORITY_HIGH   = 2,
    PRIORITY_NORMAL = 3
};

#endif
