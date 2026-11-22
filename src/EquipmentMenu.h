// EquipmentMenu.h
// Equipment logic (add, update, delete) and the CLI screens that use it.
// The logic functions have no cin/cout, so the website can use them too.
// Author: Satyam Tripathy

#ifndef BIOFIX_EQUIPMENTMENU_H
#define BIOFIX_EQUIPMENTMENU_H

#include "EquipmentList.h"
#include "MaintenanceQueue.h"
#include "ActionResult.h"

// -------------------- CHOICES --------------------

bool isValidDepartment(const std::string& department);
bool isValidType(const std::string& type);
bool isValidStatus(const std::string& status);

// -------------------- LOGIC (no cin/cout) --------------------
ActionResult addEquipmentRecord(EquipmentList& list, int id, std::string name,
                                const std::string& department, const std::string& type,
                                const std::string& status);

// Keeps status and queue in agreement (see EquipmentMenu.cpp).
ActionResult updateEquipmentRecord(EquipmentList& list, MaintenanceQueue& queue, int id,
                                   std::string name, const std::string& department,
                                   const std::string& status);

ActionResult deleteEquipmentRecord(EquipmentList& list, MaintenanceQueue& queue, int id);

// -------------------- CLI SCREENS --------------------
void displayDepartment(const EquipmentList& list, std::string department);
void addEquipment(EquipmentList& list);
void updateEquipment(EquipmentList& list, MaintenanceQueue& queue);
void deleteEquipment(EquipmentList& list, MaintenanceQueue& queue);
void departmentMenu(const EquipmentList& list);

#endif
