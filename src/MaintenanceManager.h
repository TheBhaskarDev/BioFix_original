// MaintenanceManager.h
// Maintenance logic: schedule, complete, edit, cancel, priority, manual order.
// No cin/cout here, so the command line and the website use the same rules.
// The command-line screens are in MaintenanceScreens.cpp.
// Author: Rajat Rathore

#ifndef BIOFIX_MAINTENANCEMANAGER_H
#define BIOFIX_MAINTENANCEMANAGER_H

#include "EquipmentList.h"
#include "MaintenanceQueue.h"
#include "RepairHistory.h"
#include "ActionResult.h"

// Needs the list to give each request its equipment's priority.
void loadMaintenance(MaintenanceQueue& queue, const EquipmentList& list);
bool saveMaintenanceQueue(const MaintenanceQueue& queue);   // false if it could not be written

// -------------------- LOGIC (no cin/cout) --------------------
// Adds a request; the machine becomes "Under Maintenance".
// priority 0 = automatic (from the machine type); 1 to 3 = set by hand.
ActionResult scheduleRequest(EquipmentList& list, MaintenanceQueue& queue,
                             int id, const std::string& date, std::string description,
                             int priority = 0);

// Changes one request's priority (0 = back to automatic); the request moves in the queue.
ActionResult setRequestPriority(const EquipmentList& list, MaintenanceQueue& queue,
                                int requestId, int priority);

// Finishes one request (requestId 0 = the first in the queue) and records it in the history.
ActionResult completeRequest(EquipmentList& list, MaintenanceQueue& queue,
                             RepairHistory& history, int requestId, const std::string& completedDate);

// Finishes the first request in the queue (same as completeRequest with 0).
ActionResult completeNextRequest(EquipmentList& list, MaintenanceQueue& queue,
                                 RepairHistory& history, const std::string& completedDate);

// Changes the date and description of one waiting request.
ActionResult updateRequest(MaintenanceQueue& queue, int requestId,
                           const std::string& date, std::string description);

// Manual order: move a request to a position (1 = first), put it back, or reset all.
ActionResult moveRequestToPosition(MaintenanceQueue& queue, int requestId, int position,
                                   bool confirmed = false);
// How many urgent (P1) requests a move would newly put behind the request (0 = no warning needed).
int newUrgentPassed(const MaintenanceQueue& queue, int requestId, int position);
ActionResult unpinRequest(MaintenanceQueue& queue, int requestId);
ActionResult resetManualOrder(MaintenanceQueue& queue);

// Removes one waiting request; the machine is Working again if nothing else waits.
ActionResult cancelRequest(EquipmentList& list, MaintenanceQueue& queue, int requestId);

// Notifications: requests whose date has passed or is within 'withinDays' days of today.
// Fills a new array sorted by date (earliest first; same date: most urgent first)
// using insertion sort, and returns how many. The caller must delete[] the array.
int dueRequests(const MaintenanceQueue& queue, const std::string& today, int withinDays,
                MaintenanceRequest*& due);

// Planned repairs whose day has come: their machines become "Under Maintenance".
int activateDueRequests(EquipmentList& list, MaintenanceQueue& queue);

#endif
