// MaintenanceScreens.h
// Command-line screens for maintenance (menus 9, 11, 14 to 18).
// Author: Rajat Rathore

#ifndef BIOFIX_MAINTENANCESCREENS_H
#define BIOFIX_MAINTENANCESCREENS_H

#include "EquipmentList.h"
#include "MaintenanceQueue.h"
#include "RepairHistory.h"

void scheduleMaintenance(EquipmentList& list, MaintenanceQueue& queue);           // menu 9
void processNextRequest(EquipmentList& list, MaintenanceQueue& queue,
                        RepairHistory& history);                                 // menu 11
void editMaintenanceRequest(MaintenanceQueue& queue);                                // menu 14
void cancelMaintenanceRequest(EquipmentList& list, MaintenanceQueue& queue);         // menu 15
void changeRequestPriority(const EquipmentList& list, MaintenanceQueue& queue);      // menu 16
void completeSpecificRequest(EquipmentList& list, MaintenanceQueue& queue,
                             RepairHistory& history);                                // menu 17
void changeRequestPosition(MaintenanceQueue& queue);                                 // menu 18


#endif
