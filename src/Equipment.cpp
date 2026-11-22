// Equipment.cpp
// Factory function that creates the correct Equipment subclass.
// Author: Bhaskar Dev

#include "Equipment.h"

using namespace std;

Equipment* createEquipment(int id, string name, string department,
                           string type, string status) {
    if (type == TYPE_LIFE_SUPPORT)
        return new LifeSupportEquipment(id, name, department, status);

    if (type == TYPE_IMAGING)
        return new ImagingEquipment(id, name, department, status);

    if (type == TYPE_DIAGNOSTIC)
        return new DiagnosticEquipment(id, name, department, status);

    return nullptr;   // unknown type: the caller decides what to do
}
